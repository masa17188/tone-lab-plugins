// counts memory requests while music is being processed, and the slowest block
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <vector>
static std::atomic<long> asked{0};
void* operator new(size_t n) { ++asked; return malloc(n); } void* operator new[](size_t n) { ++asked; return malloc(n); }
void* operator new(size_t n, std::align_val_t a) { ++asked; return _aligned_malloc(n, size_t(a)); } void operator delete(void* p, std::align_val_t) noexcept { _aligned_free(p); } void operator delete(void* p, size_t, std::align_val_t) noexcept { _aligned_free(p); }
void operator delete(void* p) noexcept { free(p); } void operator delete[](void* p) noexcept { free(p); } void operator delete(void* p, size_t) noexcept { free(p); } void operator delete[](void* p, size_t) noexcept { free(p); }
#include "../core/shaping.h"
int main()
{
	int bad = 0;
	for (double fs : {44100., 96000., 192000., 384000., 768000.}) for (int block : {32, 1024}) {
		shaping::Shaping t; shaping::Settings s; t.set(s); t.prepare(fs, 2); std::vector<float> a(block), b(block), c(block), d(block); float* in[2] = {a.data(), b.data()}; float* out[2] = {c.data(), d.data()};
		std::srand(1); const long before = asked; double most = 0, all = 0; int blocks = int(fs * 1.5 / block);
		for (int i = 0; i < blocks; ++i) {
			if (i % 40 == 0) { s.amount = std::rand() % 11 - 5; s.output = -(std::rand() % 12); s.only = std::rand() % 4 == 0; s.bypass = std::rand() % 4 == 0; t.set(s); }
			for (int j = 0; j < block; ++j) { const double q = 6.2831853 * 330 * (double(i) * block + j) / fs; const double u = std::fmod((double(i) * block + j) / fs, .25), k = std::exp(-u / .04) * (std::rand() / double(RAND_MAX) - .5); a[j] = float(.2 * std::sin(q) + .5 * k); b[j] = float(.2 * std::sin(q * 1.5) + .4 * k); }
			auto x = std::chrono::steady_clock::now(); t.process<float>(in, out, block); double e = std::chrono::duration<double>(std::chrono::steady_clock::now() - x).count(); all += e; if (e > most) most = e;
		}
		const long n = asked - before; bad += n != 0; printf("%s %6.0f Hz, blocks of %4d: %ld memory requests, load %.1f %% of a core, slowest block %.0f %% of its time\n", n ? "FAIL" : "PASS", fs, block, n, 100 * all / (blocks * block / fs), 100 * most / (block / fs));
	}
	return bad;
}
