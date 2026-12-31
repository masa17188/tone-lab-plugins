// Copyright (c) 2026 Marcus17. MIT licence.
#pragma once
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "public.sdk/source/vst/vstguieditor.h"

namespace puretube {

class Panel;

class Editor : public Steinberg::Vst::VSTGUIEditor, public Steinberg::IPlugViewContentScaleSupport {
public:
	static constexpr int kWidth = 600, kHeight = 506;

	explicit Editor(Steinberg::Vst::EditController* c);
	bool PLUGIN_API open(void* parent, const VSTGUI::PlatformType& type) SMTG_OVERRIDE;
	void PLUGIN_API close() SMTG_OVERRIDE;
	VSTGUI::CMessageResult notify(VSTGUI::CBaseObject* sender, const char* message) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canResize() SMTG_OVERRIDE { return Steinberg::kResultTrue; }
	Steinberg::tresult PLUGIN_API checkSizeConstraint(Steinberg::ViewRect* r) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API onSize(Steinberg::ViewRect* r) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setContentScaleFactor(ScaleFactor f) SMTG_OVERRIDE;

	OBJ_METHODS(Editor, VSTGUIEditor)
	DEFINE_INTERFACES
		DEF_INTERFACE(Steinberg::IPlugViewContentScaleSupport)
	END_DEFINE_INTERFACES(VSTGUIEditor)
	REFCOUNT_METHODS(VSTGUIEditor)

private:
	Panel* panel = nullptr;
	double content = 1;
};

}  // namespace puretube
