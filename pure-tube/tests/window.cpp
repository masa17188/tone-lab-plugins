// opens the plug-in's window far outside the screen, takes pictures and clicks the buttons: window.exe <plugin.vst3 file> <folder> [zh]
#define UNICODE
#define INITGUID
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "../plugin/ids.h"
using namespace Steinberg; using namespace Steinberg::Vst;
namespace Steinberg { DEF_CLASS_IID(IPluginFactory) DEF_CLASS_IID(IPlugView) DEF_CLASS_IID(IPlugFrame) DEF_CLASS_IID(IEditController) DEF_CLASS_IID(IComponentHandler) DEF_CLASS_IID(FUnknown) DEF_CLASS_IID(IPlugViewContentScaleSupport) }
static bool same(const TUID a, const TUID b) { return !memcmp(a, b, 16); }
static HWND W; static std::vector<std::string> events;
struct Host : IComponentHandler, IPlugFrame {
	tresult PLUGIN_API queryInterface(const TUID id, void** o) override { *o = nullptr; if (same(id, IComponentHandler::iid)) *o = (IComponentHandler*)this; else if (same(id, IPlugFrame::iid)) *o = (IPlugFrame*)this; return *o ? kResultOk : kNoInterface; }
	uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
	int open = 0;
	tresult PLUGIN_API beginEdit(ParamID) override { ++open; return kResultOk; }
	tresult PLUGIN_API performEdit(ParamID i, ParamValue v) override { char b[80]; snprintf(b, 80, "%u=%.4g%s", i, puretube::toPlain(int(i), v), open == 1 ? "" : " NOT INSIDE begin/end"); events.push_back(b); return kResultOk; }
	tresult PLUGIN_API endEdit(ParamID) override { --open; return kResultOk; }
	tresult PLUGIN_API restartComponent(int32) override { return kResultOk; }
	tresult PLUGIN_API resizeView(IPlugView* v, ViewRect* r) override { SetWindowPos(W, 0, 0, 0, r->getWidth(), r->getHeight(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); return v->onSize(r); }
} host;
static void pump(int ms) { DWORD t = GetTickCount(); MSG m; while (GetTickCount() - t < DWORD(ms)) { while (PeekMessage(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); } Sleep(3); } }
static void picture(const std::string& f, int w, int h)
{
	HDC s = GetDC(0), d = CreateCompatibleDC(s); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}; void* px; HBITMAP b = CreateDIBSection(d, &bi, 0, &px, 0, 0); SelectObject(d, b);
	BOOL ok = PrintWindow(W, d, 2 | 1); GdiFlush();
	FILE* o = fopen(f.c_str(), "wb"); BITMAPFILEHEADER fh{0x4D42, DWORD(54 + w * h * 4), 0, 0, 54}; fwrite(&fh, 14, 1, o); fwrite(&bi.bmiHeader, 40, 1, o); fwrite(px, 4, size_t(w) * h, o); fclose(o);
	printf("%s %dx%d %s\n", f.c_str(), w, h, ok ? "" : "PrintWindow failed"); DeleteObject(b); DeleteDC(d); ReleaseDC(0, s);
}
static HWND child() { HWND c = GetWindow(W, GW_CHILD); return c ? c : W; }
static void mouse(UINT m, double x, double y, double s, WPARAM k) { SendMessage(child(), m, k, MAKELPARAM(int(x * s), int(y * s))); }
static std::string click(double x, double y, double s = 1) { events.clear(); mouse(WM_MOUSEMOVE, x, y, s, 0); mouse(WM_LBUTTONDOWN, x, y, s, MK_LBUTTON); mouse(WM_LBUTTONUP, x, y, s, 0); pump(5); std::string r; for (auto& e : events) r += (r.empty() ? "" : ", ") + e; return r.empty() ? "nothing" : r; }
int main(int n, char** a)
{
	OleInitialize(nullptr); SetProcessDPIAware();
	HMODULE lib = LoadLibraryA(a[1]); if (!lib) { printf("FAIL not loaded, error %lu\n", GetLastError()); return 1; }
	if (auto f = (bool (*)())GetProcAddress(lib, "InitDll")) f();
	auto* fac = ((IPluginFactory * (*)()) GetProcAddress(lib, "GetPluginFactory"))(); IEditController* c = nullptr; TUID cid; puretube::kControllerUID.toTUID(cid);
	if (fac->createInstance(cid, IEditController::iid, (void**)&c) != kResultOk || c->initialize(nullptr) != kResultOk) { printf("FAIL controller\n"); return 1; }
	c->setComponentHandler(&host); IPlugView* v = c->createView(ViewType::kEditor); if (!v) { printf("FAIL no window\n"); return 1; }
	ViewRect r; v->getSize(&r); printf("size %dx%d\n", r.getWidth(), r.getHeight());
	WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc = DefWindowProcW; wc.lpszClassName = L"pt_test"; wc.hInstance = GetModuleHandle(0); RegisterClassExW(&wc);
	W = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"pt_test", L"", WS_POPUP, -5000, -5000, r.getWidth(), r.getHeight(), 0, 0, wc.hInstance, 0); ShowWindow(W, SW_SHOWNOACTIVATE);
	v->setFrame(&host); if (v->attached(W, kPlatformTypeHWND) != kResultOk) { printf("FAIL attach\n"); return 1; }
	pump(200); const bool zh = n > 3; std::string d = std::string(a[2]) + "/", l = zh ? "zh" : "en";
	if (n > 4) { click(458, 30); }  // language button
	c->setParamNormalized(puretube::kAdded, (20 * log10(.031) - puretube::kMeterLow) / 80); pump(700); picture(d + "w_" + l + ".bmp", 600, 506);
	if (IPlugViewContentScaleSupport* s = nullptr; v->queryInterface(IPlugViewContentScaleSupport::iid, (void**)&s) == kResultOk) { s->setContentScaleFactor(1.5f); pump(400); picture(d + "start_" + l + ".bmp", 900, 759); s->setContentScaleFactor(1.f); pump(300); s->release(); }
	int bad = 0; auto ok = [&](const char* what, const std::string& got, const std::string& want) { bool y = got == want; bad += !y; printf("%s %-28s %s%s\n", y ? "PASS" : "FAIL", what, got.c_str(), y ? "" : ("   wanted " + want).c_str()); };
	for (int i = 0; i < 8; ++i) ok("made for", click(90 + (i % 4) * 140, 80 + (i / 4) * 40), "0=" + std::to_string(i));
	ok("amount +", click(541, 188), "1=4.5"); ok("amount -", click(177, 188), "1=4"); ok("amount -", click(177, 188), "1=3.5");
	const char* up[] = {"2=0.5", "4=60", "3=10", "5=10", "6=10", "8=0"}; const char* dn[] = {"2=0", "4=50", "3=0", "5=0", "6=0", "8=-0.5"};
	for (int i = 0; i < 6; ++i) { double x = i % 2 ? 312 : 24, y = 290 + (i / 2) * 50; ok("fine +", click(x + 249, y), up[i]); ok("fine -", click(x + 15, y), dn[i]); }
	for (int i = 0; i < 3; ++i) ok("phase", click(66 + i * 90, 444), "7=" + std::to_string(i));
	ok("added only", click(510, 444), "9=1"); ok("music", click(376, 444), "9=0"); ok("off", click(535, 30), "10=1"); pump(100); picture(d + "w_" + l + "_off.bmp", 600, 506); ok("on", click(535, 30), "10=0"); ok("empty place", click(300, 5), "nothing");
	events.clear(); mouse(WM_LBUTTONDOWN, 300, 188, 1, MK_LBUTTON); for (int x = 300; x < 700; x += 20) mouse(WM_MOUSEMOVE, x, 188, 1, MK_LBUTTON); mouse(WM_LBUTTONUP, 700, 188, 1, 0); ok("drag beyond the end", events.empty() ? "nothing" : events.back(), "1=12"); ok("edits closed", std::to_string(host.open), "0");
	events.clear(); mouse(WM_LBUTTONDOWN, 359, 188, 1, MK_LBUTTON); mouse(WM_LBUTTONUP, 359, 188, 1, 0); mouse(WM_LBUTTONDBLCLK, 359, 188, 1, MK_LBUTTON); mouse(WM_LBUTTONUP, 359, 188, 1, 0); ok("double click = start value", events.empty() ? "nothing" : events.back(), "1=4"); ok("edits closed", std::to_string(host.open), "0");
	IPlugViewContentScaleSupport* sc = nullptr; if (v->queryInterface(IPlugViewContentScaleSupport::iid, (void**)&sc) == kResultOk) { sc->setContentScaleFactor(1.5f); pump(400); v->getSize(&r); printf("%s 150 %% screen: %dx%d\n", r.getWidth() == 900 && r.getHeight() == 759 ? "PASS" : "FAIL", r.getWidth(), r.getHeight()); click(90, 80, 1.5); click(156, 444, 1.5); click(561, 390, 1.5); mouse(WM_MOUSEMOVE, 300, 465, 1.5, 0); pump(900); picture(d + "w_" + l + "_150.bmp", r.getWidth(), r.getHeight()); ok("click at 150 %", click(90, 120, 1.5), "0=4"); sc->release(); } else printf("FAIL no scaling\n"), ++bad;
	ViewRect q(0, 0, 1000, 300); v->checkSizeConstraint(&q); printf("asks for 1000x300, gets %dx%d\n", q.getWidth(), q.getHeight());
	v->removed(); v->setFrame(nullptr); v->release(); for (int i = 0; i < 20; ++i) { v = c->createView(ViewType::kEditor); v->setFrame(&host); v->attached(W, kPlatformTypeHWND); pump(15); v->removed(); v->release(); } printf("PASS opened and closed 20 times\n");
	c->setComponentHandler(nullptr); c->terminate(); c->release(); fac->release(); if (auto f = (bool (*)())GetProcAddress(lib, "ExitDll")) f(); DestroyWindow(W); FreeLibrary(lib); printf("%d failures\n", bad); return bad;
}
