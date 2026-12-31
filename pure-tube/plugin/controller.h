// Copyright (c) 2026 Marcus17. MIT licence.
#pragma once
#include "ids.h"
#include "public.sdk/source/vst/vsteditcontroller.h"

namespace puretube {

class Controller : public Steinberg::Vst::EditControllerEx1 {
public:
	static Steinberg::FUnknown* create(void*) { return static_cast<Steinberg::Vst::IEditController*>(new Controller); }
	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) SMTG_OVERRIDE;
};

}  // namespace puretube
