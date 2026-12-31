// Copyright (c) 2026 Marcus17. MIT licence.
// What the windows of the plugins have in common: drawing, buttons, bars, help line, two languages, any size.
#pragma once
#include "../params.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "public.sdk/source/vst/vstguieditor.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cview.h"
#include <string>
#include <vector>

namespace tonelab {

struct Words { const char *zh, *en; };

class Panel : public VSTGUI::CView {
public:
	// ranges: one for each parameter, the number of a parameter is its place
	Panel(const VSTGUI::CRect& r, Steinberg::Vst::EditController* c, const Range* ranges, int count, int width, int height);
	void check();    // called 30 times a second: is anything different from what is on the screen?
	void release();

protected:
	enum What { kNothing, kSet, kStep, kDrag, kLang };
	struct Action { What what; int id; double value; };

	virtual void paint(VSTGUI::CDrawContext* c) = 0;
	virtual bool live() { return false; }                      // reads the meters; true: draw again
	virtual void changed(int id) { (void)id; }                 // a setting has changed

	static const char* say(const Words& w);
	static bool chinese;
	double plain(int id) const { return toPlain(range[id], control->getParamNormalized(Steinberg::Vst::ParamID(id))); }
	double meter(int id) const { return control->getParamNormalized(Steinberg::Vst::ParamID(id)); }
	static std::string number(double v, int digits, const char* unit, bool sign = false);
	void box(VSTGUI::CDrawContext* c, const VSTGUI::CRect& r, double radius, const VSTGUI::CColor& fill, const VSTGUI::CColor& edge, bool line = true);
	void text(VSTGUI::CDrawContext* c, const std::string& s, double x, double y, double w, double h, double size, const VSTGUI::CColor& color, VSTGUI::CHoriTxtAlign align = VSTGUI::kLeftText, bool bold = false);
	void button(VSTGUI::CDrawContext* c, const VSTGUI::CRect& r, const std::string& label, bool active, const Action& a, const Words& h, double size);
	void slider(VSTGUI::CDrawContext* c, const VSTGUI::CRect& r, int id, double knob, const Words& h);
	void explain(const VSTGUI::CRect& r, const Words& h) { hits.push_back({r, {kNothing, 0, 0}, h}); }
	void header(VSTGUI::CDrawContext* c, const Words& name, const Words& what, int bypass);
	void footer(VSTGUI::CDrawContext* c, const Words& idle);

	static const VSTGUI::CColor ink, soft, faint, card, edge, amber, groove, white;
	const int width, height;

private:
	struct Hit { VSTGUI::CRect r; Action act; Words help; };
	void draw(VSTGUI::CDrawContext* c) override;
	void onMouseDownEvent(VSTGUI::MouseDownEvent& e) override;
	void onMouseMoveEvent(VSTGUI::MouseMoveEvent& e) override;
	void onMouseUpEvent(VSTGUI::MouseUpEvent& e) override;
	void onMouseCancelEvent(VSTGUI::MouseCancelEvent& e) override;
	void onMouseExitEvent(VSTGUI::MouseExitEvent& e) override;
	void onMouseWheelEvent(VSTGUI::MouseWheelEvent& e) override;
	double scale() const;
	const Hit* find(VSTGUI::CPoint p) const;
	void write(int id, double v);
	void once(int id, double v);
	void move(const VSTGUI::CPoint& p);

	Steinberg::Vst::EditController* control;
	const Range* range;
	std::vector<double> seen;
	std::vector<Hit> hits;
	Words help{};
	VSTGUI::CRect rail;
	int held = -1;
};

class Editor : public Steinberg::Vst::VSTGUIEditor, public Steinberg::IPlugViewContentScaleSupport {
public:
	using Make = Panel* (*)(const VSTGUI::CRect& r, Steinberg::Vst::EditController* c);
	Editor(Steinberg::Vst::EditController* c, int width, int height, Make make);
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
	const int width, height;
	Make make;
	Panel* panel = nullptr;
	double content = 1;
};

}  // namespace tonelab
