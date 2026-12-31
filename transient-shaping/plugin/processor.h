// Copyright (c) 2026 Marcus17. MIT licence.
#pragma once
#include <atomic>
#include "../core/shaping.h"
#include "ids.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

namespace shaping {

class Processor : public Steinberg::Vst::AudioEffect {
public:
	Processor();
	static Steinberg::FUnknown* create(void*) { return static_cast<Steinberg::Vst::IAudioProcessor*>(new Processor); }
	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement* in, Steinberg::int32 nIn, Steinberg::Vst::SpeakerArrangement* out, Steinberg::int32 nOut) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 size) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setProcessing(Steinberg::TBool state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE;

private:
	Settings settings() const;
	std::atomic<double> value[kSaved];  // plain values; written by the host's thread when a preset is loaded
	Shaping fx;
	double ready = 0;
	int channels = 2, idle = 0;
	double shown[kBands + 1] = {}, peak = 0;
};

// the saved settings: a version, how many values follow, the plain values
bool readSettings(Steinberg::IBStream* s, double* v);

}  // namespace shaping
