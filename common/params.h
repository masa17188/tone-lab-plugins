// Copyright (c) 2026 Marcus17. MIT licence.
#pragma once
#include <algorithm>

namespace tonelab {

struct Range {
	double lo, hi, start;
	int steps;       // 0: continuous
	double fine;     // the window rounds to 1 / fine
};
inline double toPlain(const Range& r, double n)
{
	if (!(n >= 0)) n = 0;
	if (n > 1) n = 1;
	if (r.steps) return r.lo + std::min(r.steps, int(n * (r.steps + 1))) * (r.hi - r.lo) / r.steps;
	return r.lo + n * (r.hi - r.lo);
}
inline double toNormal(const Range& r, double v) { return !(v > r.lo) ? 0 : v >= r.hi ? 1 : (v - r.lo) / (r.hi - r.lo); }

}  // namespace tonelab
