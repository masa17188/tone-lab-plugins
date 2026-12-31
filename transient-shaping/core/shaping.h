// Transient Shaping - the first moments of a drum hit or a plucked string stand out more, or less.
// Copyright (c) 2026 Marcus17. MIT licence.
//
// How it works:
//   1. The music is split into five bands (edges at 180, 700, 2500 and 6500 Hz). The bands add up to the music again.
//   2. The level of every band is measured about 700 times a second, with a view of the next 50 ms.
//   3. A hit jumps up within 9 ms, does not go on rising, and is heard in several bands at once.
//      A sung syllable takes longer, an s-sound is only high up: they hardly count.
//   4. Only the first 30 ms or so of a hit are lifted (or lowered). The voice range is changed least.
// Where there is no hit nothing is added: the output is the delayed input, bit for bit.
// It is a matter of taste, not a repair: what a squeezed recording has lost cannot be calculated back.
// No memory is allocated and nothing waits while sound is being processed.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace shaping {

constexpr double kPi = 3.14159265358979323846;
constexpr int kBands = 5, kMostSteps = 5;
constexpr double kEdge[kBands - 1] = {180, 700, 2500, 6500};         // Hz
constexpr double kSpan[kBands] = {.024, .012, .006, .004, .004};     // how long the level of a band is averaged (s)
constexpr double kShare[kBands] = {.8, .5, .25, .9, .5};             // how much of a hit is used in each band
constexpr double kVote[kBands] = {1, 1, 1, .5, .5};                  // how much a band counts when hits are recognised
constexpr double kStrength[kMostSteps + 1] = {0, .35, .71, 1.08, 1.47, 1.93};  // about 1.5, 3, 4.5, 6 and 7.5 dB on a bass drum
constexpr double kMost = 6, kAbove = 4, kUse = .6, kCap = 14;        // dB, dB, share, dB
constexpr double kNear = .009, kRiseFrom = 4, kRiseOver = 3;         // a jump: within 9 ms, 4 dB or more, fully counted from 7 dB
constexpr double kAgreeFrom = 1, kAgreeOver = .7;                    // votes that are needed
constexpr double kAhead = .024, kPast = .06, kFall = .03;            // s

inline double level(double p) { return 10 * std::log10(p + 1e-12); }
inline double part(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline int whole(double v) { const double f = std::floor(v), r = v - f; return int(f) + (r > .5 || (r == .5 && (int(f) & 1))); }  // a half goes to the even number, as in the original

// complex, forward: natural order in, mixed order out; backward: mixed order in, natural order out, times n
class Fft {
public:
	void prepare(int size)
	{
		n = size; wr.assign(size_t(n), 0.); wi.assign(size_t(n), 0.);
		for (int half = 1; half < n; half *= 2)
			for (int j = 0; j < half; ++j) { wr[half + j] = std::cos(kPi * j / half); wi[half + j] = -std::sin(kPi * j / half); }
	}
	void forward(double* re, double* im) const
	{
		for (int half = n / 2; half >= 1; half /= 2)
			for (int s = 0; s < n; s += 2 * half) {
				double *ar = re + s, *ai = im + s, *br = ar + half, *bi = ai + half;
				const double *cr = &wr[half], *ci = &wi[half];
				for (int j = 0; j < half; ++j) {
					const double dr = ar[j] - br[j], di = ai[j] - bi[j];
					ar[j] += br[j]; ai[j] += bi[j];
					br[j] = dr * cr[j] - di * ci[j]; bi[j] = dr * ci[j] + di * cr[j];
				}
			}
	}
	void backward(double* re, double* im) const
	{
		for (int half = 1; half < n; half *= 2)
			for (int s = 0; s < n; s += 2 * half) {
				double *ar = re + s, *ai = im + s, *br = ar + half, *bi = ai + half;
				const double *cr = &wr[half], *ci = &wi[half];
				for (int j = 0; j < half; ++j) {
					const double tr = br[j] * cr[j] + bi[j] * ci[j], ti = bi[j] * cr[j] - br[j] * ci[j];
					br[j] = ar[j] - tr; bi[j] = ai[j] - ti; ar[j] += tr; ai[j] += ti;
				}
			}
	}
	int place(int k) const { int r = 0; for (int b = 1; b < n; b *= 2) { r = r * 2 + (k & 1); k >>= 1; } return r; }  // where forward() puts line k

private:
	int n = 0;
	std::vector<double> wr, wi;
};

struct Settings {
	int amount = 2;       // -5 (softer) to 5 (harder)
	double output = -4;   // dB, for everything while the effect is on
	bool only = false;    // hear only what is changed
	bool bypass = false;
};

// all lengths follow from the sample rate
struct Sizes {
	int H, M, L, W, near, span[kBands], D;
	explicit Sizes(double fs)
	{
		H = 64;
		for (int e = std::clamp(int(std::lround(std::log2(fs / 48000))), -3, 5); e != 0; e += e > 0 ? -1 : 1) H = e > 0 ? H * 2 : H / 2;
		const double dt = H / fs;
		M = std::max(1, int(.012 * fs)); L = whole(kAhead / dt); W = std::max(1, whole(kPast / dt)); near = whole(kNear / dt);
		for (int i = 0; i < kBands; ++i) span[i] = std::max(1, whole(kSpan[i] / dt));
		D = L + span[0] + 3;
	}
	int latency() const { return M + (D + 1) * H; }
};

class Shaping {
public:
	static int latency(double fs) { return Sizes(fs).latency(); }

	// not to be called while sound is being processed
	void prepare(double sampleRate, int channels)
	{
		fs = sampleRate; ch = std::clamp(channels, 1, 2); z = Sizes(fs); H = z.H; N = 2 * H;
		fft.prepare(N);
		parts = (2 * z.M + 1 + H - 1) / H;
		filters();
		for (auto* v : {&lineR, &lineI}) v->assign(size_t(parts) * N, 0.);
		for (auto* v : {&sumR, &sumI, &lowR, &lowI}) v->assign(size_t(N), 0.);
		int c = 1;
		while (c < z.latency() + H) c *= 2;
		mask = c - 1;
		for (int q = 0; q < 2; ++q) {
			music[q].assign(size_t(c), 0.);
			for (auto* v : {&in[q], &out[q], &add[q]}) v->assign(size_t(H), 0.);
			for (auto& b : band[q]) b.assign(size_t(z.D + 1) * H, 0.);
		}
		K = z.L + z.span[0] + z.near + 2 + z.span[0] + z.W + 4;
		for (auto& p : power) p.assign(size_t(K), 0.);
		for (auto& p : ahead) p.assign(size_t(z.L + 1), 0.);
		reset();
	}
	void set(const Settings& s) { now = s; if (!running) jump(); }  // before the first sound at once, later smoothly

	void reset()
	{
		for (auto* v : {&lineR, &lineI}) std::fill(v->begin(), v->end(), 0.);
		for (int q = 0; q < 2; ++q) {
			for (auto* v : {&music[q], &in[q], &out[q], &add[q]}) std::fill(v->begin(), v->end(), 0.);
			for (auto& b : band[q]) std::fill(b.begin(), b.end(), 0.);
		}
		for (auto& p : power) std::fill(p.begin(), p.end(), 0.);
		for (auto& p : ahead) std::fill(p.begin(), p.end(), level(0));
		std::memset(rise, 0, sizeof rise); std::memset(lift, 0, sizeof lift); std::memset(gain, 0, sizeof gain); std::memset(held, 0, sizeof held);
		for (auto& t : top) t = -80;
		slot = hop = pos = 0; at = 0; peak = 0;
		running = false; jump();
	}

	template <class T> void process(const T* const* x, T* const* y, int count)
	{
		if (count > 0) running = true;
		for (int i = 0; i < count;) {
			const int n = std::min(count - i, H - pos);
			for (int c = 0; c < ch; ++c) {
				double *a = &in[c][size_t(pos)], *b = &out[c][size_t(pos)];
				for (int j = 0; j < n; ++j) {  // input and output may be the same memory
					const double v = double(x[c][i + j]);
					y[c][i + j] = T(b[j]);
					a[j] = std::abs(v) < 1e6 ? v : 0;  // broken numbers from outside never get into the memories
				}
			}
			i += n; pos += n;
			if (pos == H) { pos = 0; step(); }
		}
	}

	double liftedDb(int b) const { return held[b]; }   // for the display: what was done to the last hits
	double takePeak() { const double p = peak; peak = 0; return p; }

private:
	void jump() { strength = wanted(); og = outputOf(); dg = dryOf(); }
	double wanted() const { const int a = std::clamp(now.amount, -kMostSteps, kMostSteps); return now.bypass ? 0 : a < 0 ? -kStrength[-a] : kStrength[a]; }
	double outputOf() const { const double o = now.output; return now.bypass || !(o < 0) ? 1 : std::pow(10., std::max(o, -24.) / 20); }
	double dryOf() const { return now.only && !now.bypass ? 0 : 1; }

	void filters()  // four gentle low-passes without phase shift, 24 ms long, cut into pieces of one step
	{
		int q = 64;
		while (q < fs * .2) q *= 2;
		Fft f; f.prepare(q);
		std::vector<double> re, im, h(size_t(2 * z.M + 1));
		for (int e = 0; e < kBands - 1; ++e) {
			re.assign(size_t(q), 0.); im.assign(size_t(q), 0.);
			for (int k = 0; k < q; ++k) { const double r = std::min(k, q - k) * fs / q / kEdge[e]; re[k] = 1 / (1 + r * r * r * r); }
			f.forward(re.data(), im.data());
			double sum = 0;
			for (int t = -z.M; t <= z.M; ++t) {
				const double w = std::cos(kPi / 2 * part((std::abs(t) / double(z.M) - .6) / .4)), v = re[f.place((t % q + q) % q)] * w * w;
				h[size_t(t + z.M)] = v; sum += v;
			}
			lowPartR[e].assign(size_t(parts) * N, 0.); lowPartI[e].assign(size_t(parts) * N, 0.);
			for (int p = 0; p < parts; ++p) {
				double *r = &lowPartR[e][size_t(p) * N], *i = &lowPartI[e][size_t(p) * N];
				for (int j = 0; j < H && p * H + j < int(h.size()); ++j) r[j] = h[size_t(p * H + j)] / sum / N;
				fft.forward(r, i);
			}
		}
	}

	void step()  // one step of 1.3 to 1.5 ms: H new samples are in in[], H samples are put into out[]
	{
		// the bands. Left and right travel through the transform together, as one complex number
		double *lr = &lineR[size_t(slot) * N], *li = &lineI[size_t(slot) * N];
		for (int j = 0; j < H; ++j) {
			const int64_t p = at - H + j;
			lr[j] = music[0][size_t(p & mask)]; li[j] = ch > 1 ? music[1][size_t(p & mask)] : 0;
			lr[H + j] = in[0][j]; li[H + j] = ch > 1 ? in[1][j] : 0;
		}
		fft.forward(lr, li);
		for (int c = 0; c < ch; ++c) for (int j = 0; j < H; ++j) music[c][size_t((at + j) & mask)] = in[c][j];
		double* b[2][kBands];
		for (int c = 0; c < 2; ++c) for (int i = 0; i < kBands; ++i) b[c][i] = &band[c][i][size_t(hop) * H];
		for (int e = 0; e < kBands - 1; ++e) {
			double *sr = sumR.data(), *si = sumI.data();
			std::fill(sumR.begin(), sumR.end(), 0.); std::fill(sumI.begin(), sumI.end(), 0.);
			for (int p = 0; p < parts; ++p) {
				const int s = slot - p < 0 ? slot - p + parts : slot - p;
				const double *xr = &lineR[size_t(s) * N], *xi = &lineI[size_t(s) * N], *hr = &lowPartR[e][size_t(p) * N], *hi = &lowPartI[e][size_t(p) * N];
				for (int j = 0; j < N; ++j) { sr[j] += xr[j] * hr[j] - xi[j] * hi[j]; si[j] += xr[j] * hi[j] + xi[j] * hr[j]; }
			}
			fft.backward(sr, si);
			for (int j = 0; j < H; ++j) {
				b[0][e][j] = sr[H + j] - (e ? lowR[j] : 0); lowR[j] = sr[H + j];
				if (ch > 1) { b[1][e][j] = si[H + j] - (e ? lowI[j] : 0); lowI[j] = si[H + j]; }
			}
		}
		for (int c = 0; c < ch; ++c) {
			const double* low = c ? lowI.data() : lowR.data();
			for (int j = 0; j < H; ++j) b[c][kBands - 1][j] = music[c][size_t((at + j - z.M) & mask)] - low[j];
		}
		slot = slot + 1 < parts ? slot + 1 : 0;

		listen(b);

		// the music as it was, and on top of it what the hits get
		const double kT = wanted(), oT = outputOf(), dT = dryOf(), most = H / (.05 * fs);
		strength = std::abs(kT - strength) < 1e-3 ? kT : strength + (kT - strength) * (1 - std::exp(-most));
		const double o0 = og, d0 = dg;
		og += std::clamp(oT - og, -most, most); dg += std::clamp(dT - dg, -most, most);
		for (int c = 0; c < ch; ++c) std::fill(add[c].begin(), add[c].end(), 0.);
		const int old = hop + 1 <= z.D ? hop + 1 : 0;  // the step that is heard now
		for (int i = 0; i < kBands; ++i) {
			double* u = gain[i];
			u[0] = u[1]; u[1] = u[2];
			u[2] = kCap * std::tanh((lift[i][0] + 2 * lift[i][1] + lift[i][2]) / 4 * strength / kCap);
			held[i] = std::abs(u[1]) >= std::abs(held[i]) ? u[1] : held[i] * std::exp(-H / fs / .25);
			for (int q = 0; q < 2; ++q) {
				if (std::max(std::abs(u[q]), std::abs(u[q + 1])) <= 1e-4) continue;
				const double w = q ? .5 / H : .5 + .5 / H, more = std::pow(10., (u[q + 1] - u[q]) / H / 20);
				const double first = std::pow(10., (u[q] + (u[q + 1] - u[q]) * w) / 20);
				for (int c = 0; c < ch; ++c) {
					const double* s = &band[c][i][size_t(old) * H];
					double g = first, *a = add[c].data();
					for (int j = q * H / 2, end = j + H / 2; j < end; ++j) { a[j] += s[j] * (g - 1); g *= more; }
				}
			}
		}
		hop = old;
		const int64_t from = at - z.M - int64_t(z.D) * H;
		for (int c = 0; c < ch; ++c)
			for (int j = 0; j < H; ++j) {
				double v = music[c][size_t((from + j) & mask)];
				if (d0 != 1 || dg != 1) v *= d0 + (dg - d0) * (j + 1) / H;
				v += add[c][j];
				if (o0 != 1 || og != 1) v *= o0 + (og - o0) * (j + 1) / H;
				out[c][j] = v;
				peak = std::max(peak, std::abs(v));
			}
		at += H;
	}

	void listen(double* const (*b)[kBands])  // is there a hit?
	{
		const double fade = std::exp(-H / fs / kFall);
		double fresh[kBands];
		for (int i = 0; i < kBands; ++i) {
			double e = 0;
			for (int c = 0; c < ch; ++c) for (int j = 0; j < H; ++j) e += b[c][i][j] * b[c][i][j];
			auto& P = power[i];
			std::memmove(P.data(), P.data() + 1, size_t(K - 1) * sizeof(double));
			P[size_t(K - 1)] = e / (H * ch);
			const int m = z.span[i], j = K - z.L - z.span[0];  // step j is judged now
			auto mean = [&P](int from, int to) { double s = 0; for (int k = from; k < to; ++k) s += P[size_t(k)]; return s / (to - from); };
			auto& A = ahead[i];  // the levels of step j and of the steps behind it
			std::memmove(A.data(), A.data() + 1, size_t(z.L) * sizeof(double));
			A[size_t(z.L)] = level(mean(j + z.L, j + z.L + m));
			const double l = A[0], past = level(mean(j - m - z.W, j - m)), close = level(mean(j - z.near - 2, j - z.near + 2));
			top[i] = std::max(top[i] - 2 * H / fs, l);
			const bool hot = l >= *std::max_element(A.begin(), A.end()) - 3 && l > std::max(-75., top[i] - 45);
			fresh[i] = hot ? std::max(0., l - past - kAbove) * part((l - std::max(close, past) - kRiseFrom) / kRiseOver) : 0;
		}
		double votes = 0;
		for (int i = 0; i < kBands; ++i) {
			std::memmove(rise[i], rise[i] + 1, 4 * sizeof(double));
			rise[i][4] = fresh[i];
			votes += kVote[i] * part(*std::max_element(rise[i], rise[i] + 5) / 6);
		}
		const double agreed = part((votes - kAgreeFrom) / kAgreeOver);
		for (int i = 0; i < kBands; ++i) {
			lift[i][0] = lift[i][1]; lift[i][1] = lift[i][2];
			lift[i][2] = std::max(std::min(kMost, kUse * kShare[i] * rise[i][2]) * agreed, lift[i][2] * fade);
		}
	}

	Settings now;
	double fs = 44100, strength = 0, og = 1, dg = 1, peak = 0;
	Sizes z{44100};
	bool running = false;
	int ch = 2, H = 64, N = 128, K = 0, parts = 0, slot = 0, hop = 0, pos = 0;
	int64_t at = 0, mask = 0;
	Fft fft;
	std::vector<double> music[2], in[2], out[2], add[2], band[2][kBands], lineR, lineI, lowPartR[kBands - 1], lowPartI[kBands - 1], sumR, sumI, lowR, lowI, power[kBands], ahead[kBands];
	double rise[kBands][5] = {}, lift[kBands][3] = {}, gain[kBands][3] = {}, held[kBands] = {}, top[kBands] = {};
};

}  // namespace shaping
