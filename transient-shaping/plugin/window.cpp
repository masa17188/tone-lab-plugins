// Copyright (c) 2026 Marcus17. MIT licence.
#include "window.h"
#include "../../common/ui/panel.h"
#include "../core/shaping.h"
#include "ids.h"
#include <cmath>

namespace shaping {
using namespace VSTGUI;
using namespace tonelab;

static constexpr int kWidth = 600, kHeight = 396;
static const Words kBand[kBands] = {{"低音", "Bass"}, {"中低", "Low mids"}, {"人声", "Voice range"}, {"临场", "Presence"}, {"高音", "Treble"}};
static const Words kListenTo[] = {{"音乐", "Music"}, {"只听改动", "Only what changes"}};
static const Words kHelpHarder = {"往右：鼓点和拨弦的第一下更有力。档越高越明显，好不好听由耳朵决定。", "To the right: drums and plucked strings hit harder. Go up until it stops sounding natural, then back."};
static const Words kHelpSofter = {"往左：鼓点和拨弦的第一下更柔、更松。", "To the left: the first moment of drums and plucked strings gets softer."};
static const Words kHelpZero = {"0：什么都不改。和某一档来回切换，可以公平比较。", "0: nothing is changed. Switch between 0 and a step to compare fairly."};
static const Words kHelpNow = {"每一下敲击被抬高或压低了多少。两下之间回到中线，声音不变。", "How much every hit is lifted or lowered. Between the hits the bars return to the middle: no change."};
static const Words kHelpOutput = {"整体音量。鼓点变高需要位置，所以从 −4 dB 开始；总开关关闭时不降。", "Overall level. Stronger hits need room, so it starts at −4 dB. Not used when switched off."};
static const Words kHelpPeak = {"开始播放或改设置以后的最高峰。超过 0 dB 就可能破音，点一下自动调低。", "The highest peak since the last change. Above 0 dB it can distort: click to lower the output."};
static const Words kHelpListen = {"只听被改动的部分，检查它动了什么。听完记得切回“音乐”。", "Hear only what is changed, to check it. Remember to switch back to “Music”."};

class Window : public Panel {
public:
	Window(const CRect& r, Steinberg::Vst::EditController* c) : Panel(r, c, kRange, kSaved, kWidth, kHeight) {}

private:
	bool live() override
	{
		bool again = false;
		for (int i = 0; i < kBands; ++i) {
			const double v = toPlain(kLiftRange, meter(kLift + i));
			if (std::abs(v - lift[i]) > .04) { lift[i] = v; again = true; }
		}
		if (wait > 0) --wait;
		else if (const double p = toPlain(kPeakRange, meter(kPeak)); p > peak + .04) { peak = p; again = true; }
		return again;
	}
	void changed(int id) override { (void)id; peak = kPeakRange.lo; wait = 30; }  // what was on its way when a setting changed does not count

	void paint(CDrawContext* c) override
	{
		const bool on = plain(kBypassed) < .5;
		const int amount = int(std::lround(plain(kAmount)));
		header(c, {"瞬态塑型", "Transient Shaping"}, {"鼓点和拨弦更有力，或更柔和；人声基本不动", "Drums and plucked strings hit harder, or softer. The voice hardly changes."}, kBypassed);
		const float dim = on ? 1.f : .45f;
		c->setGlobalAlpha(dim);

		text(c, say({"更柔和", "Softer"}), 24, 66, 200, 18, 12.5, amount < 0 ? amber : soft, kLeftText, amount < 0);
		text(c, say({"更有力", "Harder"}), 376, 66, 200, 18, 12.5, amount > 0 ? amber : soft, kRightText, amount > 0);
		for (int a = -kMostSteps; a <= kMostSteps; ++a) {
			const double x = 24 + (a + kMostSteps) * 50.8;
			button(c, CRect(x, 88, x + 44, 124), number(std::abs(a), 0, ""), a == amount, {kSet, kAmount, double(a)}, a < 0 ? kHelpSofter : a > 0 ? kHelpHarder : kHelpZero, 14);
		}

		box(c, CRect(24, 140, 576, 282), 10, card, edge);
		text(c, say({"现在改了多少", "What is being changed now"}), 40, 149, 300, 16, 12, soft);
		double most = 0;
		for (double v : lift) if (std::abs(v) > std::abs(most)) most = v;
		text(c, number(on ? most : 0, 1, " dB", true), 440, 146, 120, 22, 15, amber, kRightText, true);
		const double mid = 212, half = 34, full = 10;  // dB at the end of a bar
		c->setFrameColor(groove); c->setLineWidth(1); c->drawLine(CPoint(40, mid + .5), CPoint(560, mid + .5));
		for (int i = 0; i < kBands; ++i) {
			const double x = 40 + i * 106.5, w = 94, v = on ? std::clamp(lift[i] / full, -1., 1.) * half : 0;
			box(c, CRect(x, mid - half, x + w, mid + half), 5, CColor(240, 242, 245), groove, false);
			if (std::abs(v) > .4) box(c, CRect(x, std::min(mid, mid - v), x + w, std::max(mid, mid - v)), std::min(4., std::abs(v) / 2), amber, amber, false);
			c->setFillColor(faint); c->drawRect(CRect(x, mid - .5, x + w, mid + .5), kDrawFilled);
			text(c, say(kBand[i]), x, 254, w, 18, 12, ink, kCenterText);
		}
		explain(CRect(40, 146, 560, 276), kHelpNow);

		text(c, say({"输出", "Output"}), 24, 296, 120, 16, 12, soft);
		text(c, number(plain(kOutput), 1, " dB"), 188, 296, 100, 16, 12, ink, kRightText, true);
		button(c, CRect(24, 317, 56, 343), "−", false, {kStep, kOutput, -.5}, kHelpOutput, 15);
		slider(c, CRect(62, 317, 250, 343), kOutput, 6, kHelpOutput);
		button(c, CRect(256, 317, 288, 343), "+", false, {kStep, kOutput, .5}, kHelpOutput, 15);
		const bool over = on && peak > 0;
		const double lower = std::max(kRange[kOutput].lo, std::floor((plain(kOutput) - peak - .1) * 2) / 2);
		const std::string p = peak <= kPeakRange.lo + 1 ? "–" : number(peak, 1, " dB", true);
		if (over && plain(kOutput) > kRange[kOutput].lo) button(c, CRect(312, 290, 576, 312), (chinese ? "最高峰 " + p + "，超了：点这里调低" : "Peak " + p + ": too high, click to lower"), true, {kSet, kOutput, lower}, kHelpPeak, 11.5);
		else { text(c, (chinese ? "最高峰 " : "Highest peak ") + p, 312, 294, 264, 18, 12, over ? amber : soft, kRightText, over); explain(CRect(440, 290, 576, 312), kHelpPeak); text(c, say({"听什么", "Listen to"}), 312, 294, 120, 18, 12, soft); }
		for (int i = 0; i < 2; ++i) button(c, CRect(312 + i * 135, 317, 441 + i * 135, 343), say(kListenTo[i]), i == int(plain(kListen)), {kSet, kListen, double(i)}, kHelpListen, 12);

		footer(c, {"把鼠标放在任何一项上，这里会说明它是做什么的。没有鼓和拨弦的音乐几乎不变。", "Point at anything to read what it does. Music without drums or plucked strings hardly changes."});
	}

	double lift[kBands] = {}, peak = kPeakRange.lo;
	int wait = 0;
};

Steinberg::IPlugView* createWindow(Steinberg::Vst::EditController* c)
{
	return new tonelab::Editor(c, kWidth, kHeight, [](const CRect& r, Steinberg::Vst::EditController* e) -> Panel* { return new Window(r, e); });
}

}  // namespace shaping
