// Copyright (c) 2026 Marcus17. MIT licence.
#include "controller.h"
#if PURETUBE_WINDOW
#include "editor.h"
#endif
#include "processor.h"
#include "public.sdk/source/vst/vstparameters.h"

namespace puretube {
using namespace Steinberg;
using namespace Steinberg::Vst;

static void number(ParameterContainer& p, int id, const TChar* title, const TChar* unit, int digits, int32 flags = ParameterInfo::kCanAutomate)
{
	const Range& r = range(id);
	auto* q = new RangeParameter(title, ParamID(id), unit, r.lo, r.hi, r.start, 0, flags);
	q->setPrecision(digits);
	p.addParameter(q);
}
static void list(ParameterContainer& p, int id, const TChar* title, std::initializer_list<const TChar*> names)
{
	auto* q = new StringListParameter(title, ParamID(id), nullptr, ParameterInfo::kCanAutomate | ParameterInfo::kIsList);
	for (auto* n : names) q->appendString(n);
	q->getInfo().defaultNormalizedValue = toNormal(id, range(id).start);
	q->setNormalized(toNormal(id, range(id).start));
	p.addParameter(q);
}

tresult PLUGIN_API Controller::initialize(FUnknown* context)
{
	tresult r = EditControllerEx1::initialize(context);
	if (r != kResultOk) return r;
	list(parameters, kKind, STR16("Made for"), {STR16("Female voice"), STR16("Male voice"), STR16("Violin"), STR16("Cello"), STR16("Plucked strings"), STR16("Piano"), STR16("Jazz"), STR16("Any music")});
	number(parameters, kAmount, STR16("Amount"), STR16("%"), 1);
	number(parameters, kBody, STR16("Body"), STR16(""), 1);
	number(parameters, kThird, STR16("Third harmonic"), STR16("%"), 0);
	number(parameters, kFollow, STR16("Follow loudness"), STR16("%"), 0);
	number(parameters, kTail, STR16("Tail"), STR16("%"), 0);
	number(parameters, kPress, STR16("Round peaks"), STR16("%"), 0);
	list(parameters, kPhase, STR16("Phase"), {STR16("Minus"), STR16("In step"), STR16("Plus")});
	number(parameters, kLevel, STR16("Output"), STR16("dB"), 1);
	list(parameters, kOnly, STR16("Listen to"), {STR16("Music"), STR16("Added sound only")});
	parameters.addParameter(STR16("Bypass"), nullptr, 1, 0, ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypassed);
	auto* m = new RangeParameter(STR16("Added now"), kAdded, STR16("dB"), kMeterLow, kMeterHigh, kMeterLow, 0, ParameterInfo::kIsReadOnly);
	m->setPrecision(1);
	parameters.addParameter(m);
	return kResultOk;
}

tresult PLUGIN_API Controller::setComponentState(IBStream* state)
{
	double v[kSaved];
	if (!readSettings(state, v)) return kResultFalse;
	for (int i = 0; i < kSaved; ++i) setParamNormalized(ParamID(i), toNormal(i, v[i]));
	return kResultOk;
}

IPlugView* PLUGIN_API Controller::createView(FIDString name)
{
#if PURETUBE_WINDOW
	if (FIDStringsEqual(name, ViewType::kEditor)) return new Editor(this);
#endif
	(void)name;
	return nullptr;
}

}  // namespace puretube
