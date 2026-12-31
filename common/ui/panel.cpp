// Copyright (c) 2026 Marcus17. MIT licence.
#include "panel.h"
#include "vstgui/lib/cfont.h"
#include "vstgui/lib/cframe.h"
#include "vstgui/lib/cgradient.h"
#include "vstgui/lib/cgraphicspath.h"
#include "vstgui/lib/events.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#if defined(_WIN32)
#include <windows.h>
#endif

namespace tonelab {
using namespace VSTGUI;
using Steinberg::Vst::EditController;
using Steinberg::Vst::ParamID;

static bool startChinese()
{
#if defined(_WIN32)
	return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE;
#else
	return false;
#endif
}
bool Panel::chinese = startChinese();
const char* Panel::say(const Words& w) { return chinese ? w.zh : w.en; }

const CColor Panel::ink(35, 38, 43), Panel::soft(104, 110, 120), Panel::faint(168, 174, 183), Panel::card(255, 255, 255), Panel::edge(214, 218, 224), Panel::amber(196, 102, 18), Panel::groove(226, 229, 234), Panel::white(255, 255, 255);

Panel::Panel(const CRect& r, EditController* c, const Range* ranges, int count, int w, int h) : CView(r), width(w), height(h), control(c), range(ranges), seen(size_t(count), -1.)
{
	setAutosizeFlags(kAutosizeAll);
}

void Panel::check()
{
	bool again = false;
	for (size_t i = 0; i < seen.size(); ++i) {
		const double v = control->getParamNormalized(ParamID(i));
		if (v != seen[i]) { seen[i] = v; again = true; changed(int(i)); }
	}
	if (live()) again = true;
	if (again) invalid();
}

void Panel::draw(CDrawContext* c)
{
	hits.clear();
	c->setDrawMode(kAntiAliasing | kNonIntegralMode);
	CDrawContext::Transform t(*c, CGraphicsTransform().scale(scale(), scale()));
	if (auto p = owned(c->createGraphicsPath())) {
		p->addRect(CRect(0, 0, width, height));
		if (auto g = owned(CGradient::create(0, 1, CColor(247, 248, 250), CColor(228, 231, 236)))) c->fillLinearGradient(p, *g, CPoint(0, 0), CPoint(0, height));
	}
	paint(c);
	c->setGlobalAlpha(1.f);
	setDirty(false);
}

void Panel::header(CDrawContext* c, const Words& name, const Words& what, int bypass)
{
	const bool on = plain(bypass) < .5;
	text(c, say(name), 24, 11, 300, 28, 21, ink, kLeftText, true);
	text(c, say(what), 24, 41, 400, 16, 11, soft);
	button(c, CRect(width - 170, 17, width - 114, 43), chinese ? "English" : "中文", false, {kLang, 0, 0}, {}, 11);
	button(c, CRect(width - 106, 17, width - 24, 43), on ? say({"已开启", "On"}) : say({"已关闭", "Off"}), on, {kSet, bypass, on ? 1. : 0.}, {"总开关。关闭时音乐原样通过，一位不改。", "Main switch. When off, the music passes through, bit for bit."}, 12);
}

void Panel::footer(CDrawContext* c, const Words& idle)
{
	c->setGlobalAlpha(1.f);
	c->setFrameColor(edge); c->setLineWidth(1); c->drawLine(CPoint(24, height - 34.5), CPoint(width - 24, height - 34.5));
	text(c, say(help.en ? help : idle), 24, height - 28, width - 48, 18, 11.5, soft);
}

void Panel::onMouseDownEvent(MouseDownEvent& e)
{
	if (!e.buttonState.isLeft()) return;
	e.consumed = true;
	const Hit* h = find(e.mousePosition);
	if (!h) return;
	const Action a = h->act;
	if (a.what == kLang) { chinese = !chinese; help = {}; invalid(); }
	else if (a.what == kSet) once(a.id, a.value);
	else if (a.what == kStep) {
		const double s = std::abs(a.value), v = plain(a.id) / s;  // always to the next full step
		once(a.id, s * (a.value > 0 ? std::floor(v + 1 + 1e-6) : std::ceil(v - 1 - 1e-6)));
	}
	else if (a.what == kDrag) {
		if (e.clickCount == 2) { if (held < 0) once(a.id, range[a.id].start); return; }
		held = a.id; rail = h->r;
		control->beginEdit(ParamID(held));
		move(e.mousePosition);
	}
}
void Panel::onMouseMoveEvent(MouseMoveEvent& e)
{
	if (held >= 0) { move(e.mousePosition); e.consumed = true; return; }
	const Hit* h = find(e.mousePosition);
	const Words w = h ? h->help : Words{};
	if (w.en != help.en) { help = w; invalid(); }
}
void Panel::onMouseUpEvent(MouseUpEvent& e) { release(); e.consumed = true; }
void Panel::onMouseCancelEvent(MouseCancelEvent& e) { release(); e.consumed = true; }
void Panel::onMouseExitEvent(MouseExitEvent& e) { if (help.en) { help = {}; invalid(); } CView::onMouseExitEvent(e); }
void Panel::onMouseWheelEvent(MouseWheelEvent& e)
{
	if (held >= 0) return;
	if (const Hit* h = find(e.mousePosition); h && h->act.what == kDrag && e.deltaY != 0) {
		const Range& r = range[h->act.id];
		once(h->act.id, plain(h->act.id) + (e.deltaY > 0 ? 1 : -1) * std::max((r.hi - r.lo) / 100, 1 / r.fine));
		e.consumed = true;
	}
}
void Panel::release() { if (held >= 0) { control->endEdit(ParamID(held)); held = -1; } }

double Panel::scale() const { return std::max(.1, getViewSize().getWidth() / width); }
const Panel::Hit* Panel::find(CPoint p) const
{
	const double s = scale();
	p.x = (p.x - getViewSize().left) / s; p.y = (p.y - getViewSize().top) / s;
	for (auto& h : hits) if (h.r.pointInside(p)) return &h;
	return nullptr;
}
void Panel::write(int id, double v)
{
	const double n = toNormal(range[id], v);
	control->setParamNormalized(ParamID(id), n);
	control->performEdit(ParamID(id), n);
	invalid();
}
void Panel::once(int id, double v)
{
	control->beginEdit(ParamID(id));
	write(id, v);
	control->endEdit(ParamID(id));
}
void Panel::move(const CPoint& p)
{
	const Range& r = range[held];
	const double x = ((p.x - getViewSize().left) / scale() - rail.left - 7) / (rail.getWidth() - 14);
	write(held, std::round((r.lo + std::clamp(x, 0., 1.) * (r.hi - r.lo)) * r.fine) / r.fine);
}

std::string Panel::number(double v, int digits, const char* unit, bool sign)
{
	char b[48];
	if (std::abs(v) < .5 * std::pow(10, -digits)) v = 0;
	std::snprintf(b, sizeof b, sign && v > 0 ? "+%.*f%s" : "%.*f%s", digits, std::abs(v), unit);
	return v < 0 ? "−" + std::string(b) : b;
}
void Panel::box(CDrawContext* c, const CRect& r, double radius, const CColor& fill, const CColor& line_, bool line)
{
	CRect q(r);
	if (line) q.inset(.5, .5);
	if (auto p = owned(c->createRoundRectGraphicsPath(q, radius))) {
		c->setFillColor(fill); c->drawGraphicsPath(p, CDrawContext::kPathFilled);
		if (line) { c->setFrameColor(line_); c->setLineWidth(1); c->drawGraphicsPath(p, CDrawContext::kPathStroked); }
	}
}
void Panel::text(CDrawContext* c, const std::string& s, double x, double y, double w, double h, double size, const CColor& color, CHoriTxtAlign align, bool bold)
{
#if defined(_WIN32)
	const char* face = chinese ? "Microsoft YaHei UI" : "Segoe UI";
#else
	const char* face = "Helvetica Neue";
#endif
	auto f = makeOwned<CFontDesc>(face, size, bold ? kBoldFace : kNormalFace);
	c->setFont(f); c->setFontColor(color);
	c->drawString(s.c_str(), CRect(x, y, x + w, y + h), align, true);
}
void Panel::button(CDrawContext* c, const CRect& r, const std::string& label, bool active, const Action& a, const Words& h, double size)
{
	box(c, r, 7, active ? amber : card, active ? amber : edge);
	text(c, label, r.left, r.top, r.getWidth(), r.getHeight() - 1, size, active ? white : ink, kCenterText, active);
	hits.push_back({r, a, h});
}
void Panel::slider(CDrawContext* c, const CRect& r, int id, double knob, const Words& h)
{
	const Range& g = range[id];
	const double y = r.top + r.getHeight() / 2, l = r.left + 7, w = r.getWidth() - 14, p = l + w * (plain(id) - g.lo) / (g.hi - g.lo), zero = l + w * std::clamp((0 - g.lo) / (g.hi - g.lo), 0., 1.);
	box(c, CRect(l - 2, y - 2.5, l + w + 2, y + 2.5), 2.5, groove, groove, false);
	if (std::abs(p - zero) > 1) box(c, CRect(std::min(p, zero), y - 2.5, std::max(p, zero), y + 2.5), 2.5, amber, amber, false);
	const double s = l + w * (g.start - g.lo) / (g.hi - g.lo);  // where it starts
	c->setFillColor(faint); c->drawRect(CRect(s - .75, y + 5, s + .75, y + 9), kDrawFilled);
	const CRect k(p - knob, y - knob, p + knob, y + knob);
	c->setFillColor(white); c->setFrameColor(amber); c->setLineWidth(2); c->drawEllipse(k, kDrawFilledAndStroked);
	hits.push_back({r, {kDrag, id, 0}, h});
}

Editor::Editor(EditController* c, int w, int h, Make m) : VSTGUIEditor(c), width(w), height(h), make(m)
{
	setIdleRate(33);
	Steinberg::ViewRect r(0, 0, width, height);
	setRect(r);
}

bool PLUGIN_API Editor::open(void* parent, const PlatformType& type)
{
	const double w = std::max<Steinberg::int32>(rect.getWidth(), 100), h = std::max<Steinberg::int32>(rect.getHeight(), 80);
	frame = new CFrame(CRect(0, 0, w, h), this);
	frame->setTransparency(false);
	frame->setBackgroundColor(CColor(238, 240, 243));
	panel = make(CRect(0, 0, w, h), controller);
	frame->addView(panel);
	return frame->open(parent, type);
}

void PLUGIN_API Editor::close()
{
	if (panel) panel->release();
	panel = nullptr;
	if (frame) { frame->forget(); frame = nullptr; }
}

CMessageResult Editor::notify(CBaseObject* sender, const char* message)
{
	if (message == CVSTGUITimer::kMsgTimer && panel) panel->check();
	return VSTGUIEditor::notify(sender, message);
}

Steinberg::tresult PLUGIN_API Editor::checkSizeConstraint(Steinberg::ViewRect* r)
{
	if (!r) return Steinberg::kInvalidArgument;
	const double s = std::clamp(std::min(double(r->getWidth()) / width, double(r->getHeight()) / height), .7, 4.);
	r->right = r->left + int(std::lround(width * s));
	r->bottom = r->top + int(std::lround(height * s));
	return Steinberg::kResultTrue;
}

Steinberg::tresult PLUGIN_API Editor::onSize(Steinberg::ViewRect* r)
{
	if (!r) return Steinberg::kInvalidArgument;
	auto result = VSTGUIEditor::onSize(r);
	if (panel) { const CRect a(0, 0, r->getWidth(), r->getHeight()); panel->setViewSize(a); panel->setMouseableArea(a); panel->invalid(); }
	return result;
}

Steinberg::tresult PLUGIN_API Editor::setContentScaleFactor(ScaleFactor f)
{
	if (!(f > .2f && f < 10.f)) return Steinberg::kResultFalse;
	const double old = content;
	content = f;
	Steinberg::ViewRect r(rect.left, rect.top, rect.left + int(std::lround(rect.getWidth() * f / old)), rect.top + int(std::lround(rect.getHeight() * f / old)));
	if (frame && plugFrame) plugFrame->resizeView(this, &r);
	else setRect(r);
	return Steinberg::kResultTrue;
}

}  // namespace tonelab
