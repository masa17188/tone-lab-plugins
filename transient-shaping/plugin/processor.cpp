// Copyright (c) 2026 Marcus17. MIT licence.
#include <atomic>
#include "processor.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#if defined(__SSE2__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

namespace shaping {
using namespace Steinberg;
using namespace Steinberg::Vst;
using tonelab::toNormal;
using tonelab::toPlain;

// numbers so small that the processor would become slow are treated as zero while sound is being processed
struct NoDenormals {
#if defined(__SSE2__) || defined(_M_X64)
	unsigned old = _mm_getcsr();
	NoDenormals() { _mm_setcsr(old | 0x8040); }
	~NoDenormals() { _mm_setcsr(old); }
#elif defined(__aarch64__)
	uint64_t old;
	NoDenormals() { asm volatile("mrs %0, fpcr" : "=r"(old)); asm volatile("msr fpcr, %0" : : "r"(old | (1ull << 24))); }
	~NoDenormals() { asm volatile("msr fpcr, %0" : : "r"(old)); }
#endif
};

bool readSettings(IBStream* s, double* v)
{
	if (!s) return false;
	IBStreamer in(s, kLittleEndian);
	int32 version = 0, count = 0;
	if (!in.readInt32(version) || version != 1 || !in.readInt32(count) || count < 1 || count > 1000) return false;
	for (int i = 0; i < kSaved; ++i) v[i] = kRange[i].start;
	for (int i = 0; i < count; ++i) {
		double d = 0;
		if (!in.readDouble(d)) return false;
		if (i < kSaved && std::isfinite(d)) v[i] = std::min(kRange[i].hi, std::max(kRange[i].lo, d));
	}
	return true;
}

Processor::Processor()
{
	setControllerClass(kControllerUID);
	for (int i = 0; i < kSaved; ++i) value[i] = kRange[i].start;
}

tresult PLUGIN_API Processor::initialize(FUnknown* context)
{
	tresult r = AudioEffect::initialize(context);
	if (r != kResultOk) return r;
	addAudioInput(STR16("Input"), SpeakerArr::kStereo);
	addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
	return kResultOk;
}

tresult PLUGIN_API Processor::setBusArrangements(SpeakerArrangement* in, int32 nIn, SpeakerArrangement* out, int32 nOut)
{
	if (nIn != 1 || nOut != 1 || in[0] != out[0]) return kResultFalse;
	const int32 c = SpeakerArr::getChannelCount(in[0]);
	return c == 1 || c == 2 ? AudioEffect::setBusArrangements(in, nIn, out, nOut) : kResultFalse;
}

tresult PLUGIN_API Processor::canProcessSampleSize(int32 size) { return size == kSample32 || size == kSample64 ? kResultTrue : kResultFalse; }

tresult PLUGIN_API Processor::setupProcessing(ProcessSetup& setup)
{
	if (!(setup.sampleRate >= 1000 && setup.sampleRate <= 1600000)) return kResultFalse;
	return AudioEffect::setupProcessing(setup);
}

tresult PLUGIN_API Processor::setActive(TBool state)
{
	if (state) {  // all memory is taken here, before the sound starts
		SpeakerArrangement a = SpeakerArr::kStereo;
		getBusArrangement(Steinberg::Vst::kOutput, 0, a);
		channels = std::clamp(int(SpeakerArr::getChannelCount(a)), 1, 2);
		fx.set(settings());
		fx.prepare(processSetup.sampleRate, channels);
		ready = processSetup.sampleRate;
	}
	return AudioEffect::setActive(state);
}

tresult PLUGIN_API Processor::setProcessing(TBool state)
{
	if (state && ready > 0) { fx.set(settings()); fx.reset(); idle = 0; peak = 0; for (auto& s : shown) s = -1; }
	return kResultOk;
}

Settings Processor::settings() const
{
	Settings s;
	s.amount = int(std::lround(value[kAmount])); s.output = value[kOutput]; s.only = value[kListen] > .5; s.bypass = value[kBypassed] > .5;
	return s;
}

tresult PLUGIN_API Processor::process(ProcessData& data)
{
	if (data.inputParameterChanges)
		for (int32 i = 0, n = data.inputParameterChanges->getParameterCount(); i < n; ++i)
			if (IParamValueQueue* q = data.inputParameterChanges->getParameterData(i)) {
				int32 at = 0; ParamValue v = 0;
				const ParamID id = q->getParameterId();
				if (id < kSaved && q->getPointCount() > 0 && q->getPoint(q->getPointCount() - 1, at, v) == kResultTrue) value[id] = toPlain(kRange[id], v);  // every change is smoothed inside
			}
	fx.set(settings());
	if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 1) return kResultOk;
	NoDenormals guard;
	AudioBusBuffers& out = data.outputs[0];
	const int32 n = data.numSamples;
	const bool d64 = data.symbolicSampleSize == kSample64;
	const int have = data.numInputs > 0 ? std::min(data.inputs[0].numChannels, out.numChannels) : 0;
	out.silenceFlags = 0;
	if (have < channels || ready <= 0) {  // nothing connected: silence
		for (int32 c = 0; c < out.numChannels; ++c)
			if (d64) { if (out.channelBuffers64[c]) std::memset(out.channelBuffers64[c], 0, size_t(n) * sizeof(double)); }
			else if (out.channelBuffers32[c]) std::memset(out.channelBuffers32[c], 0, size_t(n) * sizeof(float));
		out.silenceFlags = (uint64(1) << out.numChannels) - 1;
		return kResultOk;
	}
	const uint64 all = (uint64(1) << channels) - 1;
	const bool silent = (data.inputs[0].silenceFlags & all) == all;
	idle = silent ? std::min(idle + n, int32(1) << 30) : 0;
	if (d64) fx.process<double>(data.inputs[0].channelBuffers64, out.channelBuffers64, n);
	else fx.process<float>(data.inputs[0].channelBuffers32, out.channelBuffers32, n);
	if (silent && idle > int32(getTailSamples()) + n) out.silenceFlags = all;
	peak = std::max(fx.takePeak(), peak * std::exp(-n / processSetup.sampleRate / .4));
	if (data.outputParameterChanges)  // for the display
		for (int i = 0; i <= kBands; ++i) {
			const double v = i < kBands ? toNormal(kLiftRange, fx.liftedDb(i)) : toNormal(kPeakRange, 20 * std::log10(peak + 1e-9));
			if (std::abs(v - shown[i]) < .0005) continue;
			int32 at = 0;
			if (IParamValueQueue* q = data.outputParameterChanges->addParameterData(i < kBands ? ParamID(kLift + i) : ParamID(kPeak), at)) { q->addPoint(0, v, at); shown[i] = v; }
		}
	return kResultOk;
}

tresult PLUGIN_API Processor::setState(IBStream* state)
{
	double v[kSaved];
	if (!readSettings(state, v)) return kResultFalse;
	for (int i = 0; i < kSaved; ++i) value[i] = v[i];
	return kResultOk;
}

tresult PLUGIN_API Processor::getState(IBStream* state)
{
	if (!state) return kResultFalse;
	IBStreamer out(state, kLittleEndian);
	out.writeInt32(1);
	out.writeInt32(kSaved);
	for (auto& v : value) out.writeDouble(v);
	return kResultOk;
}

uint32 PLUGIN_API Processor::getLatencySamples() { return processSetup.sampleRate > 0 ? uint32(Shaping::latency(processSetup.sampleRate)) : 0; }
uint32 PLUGIN_API Processor::getTailSamples() { return getLatencySamples(); }

}  // namespace shaping
