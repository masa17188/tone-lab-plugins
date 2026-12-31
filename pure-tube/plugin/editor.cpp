// Copyright (c) 2026 Marcus17. MIT licence.
#include "editor.h"
#include "ids.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cfont.h"
#include "vstgui/lib/cframe.h"
#include "vstgui/lib/cgradient.h"
#include "vstgui/lib/cgraphicspath.h"
#include "vstgui/lib/cview.h"
#include "vstgui/lib/events.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#if defined(_WIN32)
#include <windows.h>
#endif

namespace puretube {
using namespace VSTGUI;
using Steinberg::Vst::EditController;

struct Words { const char *zh, *en; };
static const Words kKinds[] = {{"女声", "Female voice"}, {"男声", "Male voice"}, {"小提琴", "Violin"}, {"大提琴", "Cello"}, {"拨弦", "Plucked strings"}, {"钢琴", "Piano"}, {"爵士", "Jazz"}, {"任何音乐", "Any music"}};
static const Words kPhases[] = {{"反相", "Minus"}, {"跟随音乐", "In step"}, {"同相", "Plus"}};
static const Words kListen[] = {{"音乐", "Music"}, {"只听新加的", "Added only"}};
struct Fine { int id; Words name; const char* unit; double step; Words help; };
static const Fine kFine[] = {
	{kBody, {"厚亮", "Body"}, "", .5, {"往左更厚：中低音更饱满。往右更亮：声音更清晰、更靠前。", "Left: fuller, richer low mids. Right: brighter, clearer and closer."}},
	{kFollow, {"强弱跟随", "Follow loudness"}, " %", 10, {"往右：高潮时更浓。往左：轻处更浓，高潮收干净。0：轻响都一样。", "Right: more at climaxes. Left: more in soft passages, clean when loud. 0: always the same."}},
	{kThird, {"力度（3 次谐波）", "Force (3rd harmonic)"}, " %", 10, {"占 2 次谐波的百分比。100 % 以上声音更硬、更冲。", "Share of the 2nd harmonic. Above 100 % the sound gets harder and more forward."}},
	{kTail, {"余韵", "Tail"}, " %", 10, {"只对拨弦和钢琴有用：琴音退下去时，胆味退得慢一点。", "Plucked strings and piano only: as a note fades, the warmth fades more slowly."}},
	{kPress, {"峰值压圆", "Rounded peaks"}, " %", 10, {"把最尖的峰值磨圆，更紧实。会改动原声，0 就是不动。", "Rounds the sharpest peaks: denser. This changes the music itself; 0 leaves it alone."}},
	{kLevel, {"输出", "Output"}, " dB", .5, {"总音量。加了泛音后如果觉得更响，可以在这里拉低。", "Overall level. Lower it to compare at equal loudness."}},
};
static const Words kHelpAmount = {"2 次谐波加多少，占原音的百分比。4 % 是起点，用耳朵决定。", "How much 2nd harmonic is added, in % of the note. Start at 4 % and let your ears decide."};
static const Words kHelpKind = {"预设：选你在听的声音。同一音高范围里的其他声音也会加上，范围以外尽量不碰。", "Presets: choose what you listen to. Other sounds in the same pitch range get overtones too."};
static const Words kHelpNow = {"现在真正加进去的量，和音乐相比。没有这种声音时会自己降下来。", "What is really being added now, against the music. It falls by itself when there is nothing to work on."};
static const Words kHelpPhase = {"只改变新加泛音的方向，原声不动。一般用“跟随音乐”。", "Only turns the added overtones, never the music. “In step” suits most music."};
static const Words kHelpOnly = {"只听新加的部分，方便检查它到底加了什么。听完记得切回“音乐”。", "Hear only what is added, to check it. Remember to switch back to “Music”."};

static bool startChinese()
{
#if defined(_WIN32)
	return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE;
#else
	return false;
#endif
}
static bool chinese = startChinese();
static const char* say(const Words& w) { return chinese ? w.zh : w.en; }

static const CColor kInk(35, 38, 43), kSoft(104, 110, 120), kFaint(168, 174, 183), kCard(255, 255, 255), kEdge(214, 218, 224), kAmber(196, 102, 18), kAmberSoft(250, 236, 220), kGroove(226, 229, 234), kWhite(255, 255, 255);

class Panel : public CView {
public:
	Panel(const CRect& r, EditController* c) : CView(r), control(c)
	{
		for (int i = 0; i < kSaved; ++i) seen[i] = -1;
		setAutosizeFlags(kAutosizeAll);
	}

	// called 30 times a second: is anything different from what is on the screen?
	void check()
	{
		bool changed = false;
		for (int i = 0; i < kSaved; ++i) {
			const double v = control->getParamNormalized(Steinberg::Vst::ParamID(i));
			if (v != seen[i]) { seen[i] = v; changed = true; }
		}
		const double t = std::pow(10, (kMeterLow + control->getParamNormalized(kAdded) * (kMeterHigh - kMeterLow)) / 20) * 100;  // % of the music
		const double m = now + (t - now) * (t > now ? .5 : .12);
		if (std::abs(m - now) > .004) { now = m; changed = true; }
		if (changed) invalid();
	}

	void draw(CDrawContext* c) override
	{
		const CRect area = getViewSize();
		hits.clear();
		c->setDrawMode(kAntiAliasing | kNonIntegralMode);
		CDrawContext::Transform t(*c, CGraphicsTransform().scale(scale(), scale()));
		if (auto p = owned(c->createGraphicsPath())) {
			p->addRect(CRect(0, 0, Editor::kWidth, Editor::kHeight));
			if (auto g = owned(CGradient::create(0, 1, CColor(247, 248, 250), CColor(228, 231, 236)))) c->fillLinearGradient(p, *g, CPoint(0, 0), CPoint(0, Editor::kHeight));
		}
		const bool on = plain(kBypassed) < .5;

		text(c, "Pure Tube", 24, 12, 220, 28, 21, kInk, kLeftText, true);
		text(c, say({"加上电子管的二次谐波，有为人声和乐器调好的预设", "Tube warmth, with presets for voices and instruments"}), 24, 37, 330, 16, 11, kSoft);
		button(c, CRect(430, 17, 486, 43), chinese ? "English" : "中文", false, {kLang, 0, 0}, {}, 11);
		button(c, CRect(494, 17, 576, 43), on ? say({"已开启", "On"}) : say({"已关闭", "Off"}), on, {kSet, kBypassed, on ? 1. : 0.}, {"总开关。关闭时音乐原样通过，一位不改。", "Main switch. When off, the music passes bit for bit unchanged."}, 12);

		c->setGlobalAlpha(on ? 1.f : .45f);
		const int kind = int(plain(kKind));
		for (int i = 0; i < 8; ++i) {
			const double x = 24 + (i % 4) * 140, y = 64 + (i / 4) * 40;
			button(c, CRect(x, y, x + 132, y + 32), say(kKinds[i]), i == kind, {kSet, kKind, double(i)}, kHelpKind, 12.5);
		}

		box(c, CRect(24, 148, 576, 246), 10, kCard, kEdge);
		text(c, say({"加多少", "Amount"}), 40, 157, 110, 16, 12, kSoft);
		text(c, number(plain(kAmount), 1, " %"), 40, 172, 120, 34, 26, kInk, kLeftText, true);
		button(c, CRect(158, 172, 196, 204), "−", false, {kStep, kAmount, -.5}, kHelpAmount, 18);
		slider(c, CRect(208, 172, 510, 204), kAmount, 9, kHelpAmount);
		button(c, CRect(522, 172, 560, 204), "+", false, {kStep, kAmount, .5}, kHelpAmount, 18);
		text(c, say({"现在加了", "Added now"}), 40, 216, 120, 18, 12, kSoft);
		const CRect m(208, 221, 510, 229);
		box(c, m, 4, kGroove, kGroove, false);
		const double part = std::clamp(now / range(kAmount).hi, 0., 1.);
		if (part > .003) box(c, CRect(m.left, m.top, m.left + std::max(8., part * m.getWidth()), m.bottom), 4, kAmber, kAmber, false);
		text(c, number(now, 1, " %"), 514, 214, 48, 22, 13, kAmber, kRightText, true);
		hits.push_back({CRect(40, 210, 560, 240), {kNothing, 0, 0}, kHelpNow});

		for (int i = 0; i < 6; ++i) {
			const Fine& f = kFine[i];
			const double x = i % 2 ? 312 : 24, y = 260 + (i / 2) * 50;
			const bool useful = f.id != kTail || kind == 4 || kind == 5;
			c->setGlobalAlpha((on ? 1.f : .45f) * (useful ? 1.f : .4f));
			text(c, say(f.name), x, y, 170, 16, 12, kSoft);
			text(c, value(f), x + 164, y, 100, 16, 12, kInk, kRightText, true);
			button(c, CRect(x, y + 19, x + 30, y + 41), "−", false, {kStep, f.id, -f.step}, f.help, 14);
			slider(c, CRect(x + 38, y + 19, x + 226, y + 41), f.id, 5, f.help);
			button(c, CRect(x + 234, y + 19, x + 264, y + 41), "+", false, {kStep, f.id, f.step}, f.help, 14);
		}
		c->setGlobalAlpha(on ? 1.f : .45f);

		text(c, say({"泛音怎么加", "How overtones are added"}), 24, 412, 200, 16, 12, kSoft);
		for (int i = 0; i < 3; ++i) button(c, CRect(24 + i * 90, 431, 108 + i * 90, 457), say(kPhases[i]), i == int(plain(kPhase)), {kSet, kPhase, double(i)}, kHelpPhase, 12);
		text(c, say({"听什么", "Listen to"}), 312, 412, 200, 16, 12, kSoft);
		for (int i = 0; i < 2; ++i) button(c, CRect(312 + i * 135, 431, 441 + i * 135, 457), say(kListen[i]), i == int(plain(kOnly)), {kSet, kOnly, double(i)}, kHelpOnly, 12);
		c->setGlobalAlpha(1.f);

		c->setFrameColor(kEdge); c->setLineWidth(1); c->drawLine(CPoint(24, 471.5), CPoint(576, 471.5));
		std::string h = help.en ? say(help) : say({"把鼠标放在任何一项上，这里会说明它是做什么的。双击横条回到起点。", "Point at anything to read what it does. Double-click a bar to go back to its start."});
		text(c, h, 24, 478, 552, 18, 11.5, kSoft);
		setDirty(false);
		(void)area;
	}

	void onMouseDownEvent(MouseDownEvent& e) override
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
			if (e.clickCount == 2) { if (held < 0) once(a.id, range(a.id).start); return; }
			held = a.id; rail = h->r;
			control->beginEdit(Steinberg::Vst::ParamID(held));
			move(e.mousePosition);
		}
	}
	void onMouseMoveEvent(MouseMoveEvent& e) override
	{
		if (held >= 0) { move(e.mousePosition); e.consumed = true; return; }
		const Hit* h = find(e.mousePosition);
		const Words w = h ? h->help : Words{};
		if (w.en != help.en) { help = w; invalid(); }
	}
	void onMouseUpEvent(MouseUpEvent& e) override { release(); e.consumed = true; }
	void onMouseCancelEvent(MouseCancelEvent& e) override { release(); e.consumed = true; }
	void onMouseExitEvent(MouseExitEvent& e) override { if (help.en) { help = {}; invalid(); } CView::onMouseExitEvent(e); }
	void onMouseWheelEvent(MouseWheelEvent& e) override
	{
		if (held >= 0) return;
		if (const Hit* h = find(e.mousePosition); h && h->act.what == kDrag && e.deltaY != 0) {
			const Range& r = range(h->act.id);
			once(h->act.id, plain(h->act.id) + (e.deltaY > 0 ? 1 : -1) * (r.hi - r.lo) / 100);
			e.consumed = true;
		}
	}
	void release() { if (held >= 0) { control->endEdit(Steinberg::Vst::ParamID(held)); held = -1; } }

private:
	enum What { kNothing, kSet, kStep, kDrag, kLang };
	struct Action { What what; int id; double value; };
	struct Hit { CRect r; Action act; Words help; };

	double scale() const { return std::max(.1, getViewSize().getWidth() / Editor::kWidth); }
	double plain(int id) const { return toPlain(id, control->getParamNormalized(Steinberg::Vst::ParamID(id))); }
	const Hit* find(CPoint p) const
	{
		const double s = scale();
		p.x = (p.x - getViewSize().left) / s; p.y = (p.y - getViewSize().top) / s;
		for (auto& h : hits) if (h.r.pointInside(p)) return &h;
		return nullptr;
	}
	void write(int id, double v)
	{
		const double n = toNormal(id, v);
		control->setParamNormalized(Steinberg::Vst::ParamID(id), n);
		control->performEdit(Steinberg::Vst::ParamID(id), n);
		invalid();
	}
	void once(int id, double v)
	{
		control->beginEdit(Steinberg::Vst::ParamID(id));
		write(id, v);
		control->endEdit(Steinberg::Vst::ParamID(id));
	}
	void move(const CPoint& p)
	{
		const Range& r = range(held);
		const double x = ((p.x - getViewSize().left) / scale() - rail.left - 7) / (rail.getWidth() - 14), fine = held == kAmount || held == kBody || held == kLevel ? 10 : 1;
		write(held, std::round((r.lo + std::clamp(x, 0., 1.) * (r.hi - r.lo)) * fine) / fine);
	}

	static std::string number(double v, int digits, const char* unit, bool sign = false)
	{
		char b[48];
		if (std::abs(v) < .5 * std::pow(10, -digits)) v = 0;
		std::snprintf(b, sizeof b, sign && v > 0 ? "+%.*f%s" : "%.*f%s", digits, std::abs(v), unit);
		return v < 0 ? "−" + std::string(b) : b;
	}
	std::string value(const Fine& f) const
	{
		const bool tenth = f.id == kBody || f.id == kLevel;
		return number(plain(f.id), tenth ? 1 : 0, f.unit, f.id == kBody || f.id == kFollow);
	}

	void box(CDrawContext* c, const CRect& r, double radius, const CColor& fill, const CColor& edge, bool line = true)
	{
		CRect q(r);
		if (line) q.inset(.5, .5);
		if (auto p = owned(c->createRoundRectGraphicsPath(q, radius))) {
			c->setFillColor(fill); c->drawGraphicsPath(p, CDrawContext::kPathFilled);
			if (line) { c->setFrameColor(edge); c->setLineWidth(1); c->drawGraphicsPath(p, CDrawContext::kPathStroked); }
		}
	}
	void text(CDrawContext* c, const std::string& s, double x, double y, double w, double h, double size, const CColor& color, CHoriTxtAlign align = kLeftText, bool bold = false)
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
	void button(CDrawContext* c, const CRect& r, const char* label, bool active, const Action& a, const Words& h, double size)
	{
		box(c, r, 7, active ? kAmber : kCard, active ? kAmber : kEdge);
		text(c, label, r.left, r.top, r.getWidth(), r.getHeight() - 1, size, active ? kWhite : kInk, kCenterText, active);
		hits.push_back({r, a, h});
	}
	void slider(CDrawContext* c, const CRect& r, int id, double knob, const Words& h)
	{
		const Range& g = range(id);
		const double y = r.top + r.getHeight() / 2, l = r.left + 7, w = r.getWidth() - 14, p = l + w * (plain(id) - g.lo) / (g.hi - g.lo), zero = l + w * std::clamp((0 - g.lo) / (g.hi - g.lo), 0., 1.);
		box(c, CRect(l - 2, y - 2.5, l + w + 2, y + 2.5), 2.5, kGroove, kGroove, false);
		if (std::abs(p - zero) > 1) box(c, CRect(std::min(p, zero), y - 2.5, std::max(p, zero), y + 2.5), 2.5, kAmber, kAmber, false);
		const double s = l + w * (g.start - g.lo) / (g.hi - g.lo);  // where it starts
		c->setFillColor(kFaint); c->drawRect(CRect(s - .75, y + 5, s + .75, y + 9), kDrawFilled);
		const CRect k(p - knob, y - knob, p + knob, y + knob);
		c->setFillColor(kWhite); c->setFrameColor(kAmber); c->setLineWidth(2); c->drawEllipse(k, kDrawFilledAndStroked);
		hits.push_back({r, {kDrag, id, 0}, h});
	}

	EditController* control;
	std::vector<Hit> hits;
	double seen[kSaved], now = 0;
	Words help{};
	CRect rail;
	int held = -1;
};

Editor::Editor(EditController* c) : VSTGUIEditor(c)
{
	setIdleRate(33);
	Steinberg::ViewRect r(0, 0, kWidth, kHeight);
	setRect(r);
}

bool PLUGIN_API Editor::open(void* parent, const PlatformType& type)
{
	const double w = std::max<Steinberg::int32>(rect.getWidth(), 100), h = std::max<Steinberg::int32>(rect.getHeight(), 80);
	frame = new CFrame(CRect(0, 0, w, h), this);
	frame->setTransparency(false);
	frame->setBackgroundColor(CColor(238, 240, 243));
	panel = new Panel(CRect(0, 0, w, h), controller);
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
	const double s = std::clamp(std::min(double(r->getWidth()) / kWidth, double(r->getHeight()) / kHeight), .7, 4.);
	r->right = r->left + int(std::lround(kWidth * s));
	r->bottom = r->top + int(std::lround(kHeight * s));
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

}  // namespace puretube
