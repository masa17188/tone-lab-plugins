// Copyright (c) 2026 Marcus17. MIT licence.
#include "controller.h"
#if WITH_WINDOW
#include "window.h"
#endif
#include "processor.h"
#include "public.sdk/source/vst/vstparameters.h"

namespace shaping {
using namespace Steinberg;
using namespace Steinberg::Vst;
using tonelab::toNormal;

static void list(ParameterContainer& p, int id, const TChar* title, std::initializer_list<const TChar*> names)
{
	auto* q = new StringListParameter(title, ParamID(id), nullptr, ParameterInfo::kCanAutomate | ParameterInfo::kIsList);
	for (auto* n : names) q->appendString(n);
	q->getInfo().defaultNormalizedValue = toNormal(kRange[id], kRange[id].start);
	q->setNormalized(q->getInfo().defaultNormalizedValue);
	p.addParameter(q);
}
static void number(ParameterContainer& p, ParamID id, const TChar* title, const tonelab::Range& r, int32 flags)
{
	auto* q = new RangeParameter(title, id, STR16("dB"), r.lo, r.hi, r.start, 0, flags);
	q->setPrecision(1);
	p.addParameter(q);
}

tresult PLUGIN_API Controller::initialize(FUnknown* context)
{
	tresult r = EditControllerEx1::initialize(context);
	if (r != kResultOk) return r;
	list(parameters, kAmount, STR16("Attacks"), {STR16("Softer 5"), STR16("Softer 4"), STR16("Softer 3"), STR16("Softer 2"), STR16("Softer 1"), STR16("0"), STR16("Harder 1"), STR16("Harder 2"), STR16("Harder 3"), STR16("Harder 4"), STR16("Harder 5")});
	number(parameters, kOutput, STR16("Output"), kRange[kOutput], ParameterInfo::kCanAutomate);
	list(parameters, kListen, STR16("Listen to"), {STR16("Music"), STR16("Only what changes")});
	parameters.addParameter(STR16("Bypass"), nullptr, 1, 0, ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypassed);
	static const TChar* bands[kBands] = {STR16("Bass now"), STR16("Low mids now"), STR16("Voice range now"), STR16("Presence now"), STR16("Treble now")};
	for (int i = 0; i < kBands; ++i) number(parameters, kLift + i, bands[i], kLiftRange, ParameterInfo::kIsReadOnly);
	number(parameters, kPeak, STR16("Peak now"), kPeakRange, ParameterInfo::kIsReadOnly);
	return kResultOk;
}

tresult PLUGIN_API Controller::setComponentState(IBStream* state)
{
	double v[kSaved];
	if (!readSettings(state, v)) return kResultFalse;
	for (int i = 0; i < kSaved; ++i) setParamNormalized(ParamID(i), toNormal(kRange[i], v[i]));
	return kResultOk;
}

IPlugView* PLUGIN_API Controller::createView(FIDString name)
{
#if WITH_WINDOW
	if (FIDStringsEqual(name, ViewType::kEditor)) return createWindow(this);
#endif
	(void)name;
	return nullptr;
}

}  // namespace shaping
