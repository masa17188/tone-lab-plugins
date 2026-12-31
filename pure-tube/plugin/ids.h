// Copyright (c) 2026 Marcus17. MIT licence.
#pragma once
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace puretube {

static const Steinberg::FUID kProcessorUID(0x6F1C2A94, 0x3B7D4E15, 0x9A08D4C6, 0x51E27B3F);
static const Steinberg::FUID kControllerUID(0xC47E90D1, 0x58AB4F62, 0xB3176E2C, 0x0D94F8A5);

// new ones only at the end: saved settings count on the order
enum ParamId : Steinberg::Vst::ParamID { kKind, kAmount, kBody, kThird, kFollow, kTail, kPress, kPhase, kLevel, kOnly, kBypassed, kSaved, kAdded = 100 };

struct Range {
	double lo, hi, start;
	int steps;
};
inline const Range& range(int id)
{
	static const Range R[kSaved] = {{0, 7, 0, 7}, {0, 12, 4, 0}, {-5, 5, 0, 0}, {0, 180, 0, 0}, {-100, 100, 50, 0}, {0, 100, 0, 0}, {0, 100, 0, 0}, {0, 2, 1, 2}, {-12, 0, 0, 0}, {0, 1, 0, 1}, {0, 1, 0, 1}};
	return R[id];
}
inline double toPlain(int id, double n)
{
	const Range& r = range(id);
	if (!(n >= 0)) n = 0;
	if (n > 1) n = 1;
	if (r.steps) { double v = double(int(n * (r.steps + 1))); return r.lo + (v > r.steps ? r.steps : v); }
	return r.lo + n * (r.hi - r.lo);
}
inline double toNormal(int id, double v) { const Range& r = range(id); return v <= r.lo || !(v == v) ? 0 : v >= r.hi ? 1 : (v - r.lo) / (r.hi - r.lo); }

constexpr double kMeterLow = -80, kMeterHigh = 0;  // dB, what the display can show

}  // namespace puretube
