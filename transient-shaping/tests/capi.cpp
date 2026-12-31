// test access from Python (ctypes); not part of the plugin
#include "../core/shaping.h"
#include <chrono>
using namespace shaping;
#define API extern "C" __declspec(dllexport)
API void* ts_new(double fs, int ch) { auto* p = new Shaping; p->prepare(fs, ch); return p; }
API void ts_free(void* p) { delete static_cast<Shaping*>(p); }
API void ts_set(void* p, const double* v) { Settings s; s.amount = int(v[0]); s.output = v[1]; s.only = v[2] > .5; s.bypass = v[3] > .5; static_cast<Shaping*>(p)->set(s); }
API void ts_reset(void* p) { static_cast<Shaping*>(p)->reset(); }
API int ts_latency(double fs) { return Shaping::latency(fs); }
API double ts_lifted(void* p, int b) { return static_cast<Shaping*>(p)->liftedDb(b); }
template <class T> static double run(void* p, int ch, const T* x, T* y, int n, int block)
{
	const auto t = std::chrono::steady_clock::now();
	for (int i = 0; i < n; i += block) { const T* a[2] = {x + i, x + (ch - 1) * n + i}; T* b[2] = {y + i, y + (ch - 1) * n + i}; static_cast<Shaping*>(p)->process(a, b, std::min(block, n - i)); }
	return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
}
API double ts_run(void* p, int ch, const double* x, double* y, int n, int block) { return run(p, ch, x, y, n, block); }
API double ts_run32(void* p, int ch, const float* x, float* y, int n, int block) { return run(p, ch, x, y, n, block); }
