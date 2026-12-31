// test access from Python (ctypes); not part of the plugin
#include "../core/puretube.h"
#include <chrono>
using namespace puretube;
extern "C" {
__declspec(dllexport) void* pt_new(double fs, int ch) { auto* p = new PureTube; p->prepare(fs, ch); return p; }
__declspec(dllexport) void pt_free(void* p) { delete static_cast<PureTube*>(p); }
__declspec(dllexport) void pt_set(void* p, const double* v) { Settings s; s.kind = int(v[0]); s.amount = v[1]; s.body = v[2]; s.third = v[3]; s.follow = v[4]; s.tail = v[5]; s.press = v[6]; s.phase = int(v[7]); s.output = v[8]; s.only = v[9] > .5; s.bypass = v[10] > .5; static_cast<PureTube*>(p)->set(s); }
__declspec(dllexport) void pt_reset(void* p) { static_cast<PureTube*>(p)->reset(); }
__declspec(dllexport) int pt_latency(void* p) { return static_cast<PureTube*>(p)->latencySamples(); }
__declspec(dllexport) double pt_meter(void* p) { return static_cast<PureTube*>(p)->addedDb(); }
__declspec(dllexport) double pt_run(void* p, const double* l, const double* r, double* ol, double* orr, int n, int block) {
	auto t = std::chrono::steady_clock::now(); double worst = 0;
	for (int i = 0; i < n; i += block) { const double* x[2] = {l + i, r + i}; double* y[2] = {ol + i, orr + i}; static_cast<PureTube*>(p)->process(x, y, std::min(block, n - i)); }
	(void)worst; return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }
__declspec(dllexport) void pt_run32(void* p, const float* l, const float* r, float* ol, float* orr, int n, int block) {
	for (int i = 0; i < n; i += block) { const float* x[2] = {l + i, r + i}; float* y[2] = {ol + i, orr + i}; static_cast<PureTube*>(p)->process(x, y, std::min(block, n - i)); } }
}
