// Pure Tube - warm overtones that keep in step with the music.
// The music itself passes untouched; the overtones of a chosen region are made separately and added on top.
// Copyright (c) 2026 Marcus17. MIT licence.
//
// How it works, one channel at a time:
//   1. The music is brought down to about 22 kHz (the region that is used ends near 1.9 kHz, its overtones near 5.7 kHz).
//   2. A bank of causal filters splits it into bands, narrow enough to keep the notes of a chord apart.
//   3. Every band measures its own momentary pitch and undoes the turn and the loss its filter caused at that pitch.
//   4. The band is squared (second harmonic) and, if wanted, cubed (third), relative to its own level: every note gets the same share.
//   5. The overtone is turned in step with what the music has at that pitch itself, so that it adds instead of cancelling.
// No memory is allocated and nothing waits while sound is being processed.
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace puretube {

constexpr double kPi = 3.14159265358979323846;
constexpr int kMaxBands = 64;
constexpr int kPiece = 32;       // band samples per step of the turn
constexpr int kControl = 256;    // band samples per step of the slow level measurements (about 12 ms)

enum Kind { Female, Male, Violin, Cello, Plucked, Piano, Jazz, All, kKinds };

struct Mode {
	double lo, hi, turn, low, tilt;  // region from - to, pitch where the tilt turns, lowest pitch (Hz), tilt in dB per octave
	double share, shareB;            // share at amount 1, without and with breathing
	double onset;                    // clean beginning of a note (ms)
	bool apart;                      // left and right each for themselves
	int perOct;                      // bands per octave
	bool rings;                      // notes that fade by themselves: "tail" works
};

inline const Mode& mode(int k)
{
	static const Mode M[kKinds] = {
	    {160, 950, 390, 76, -2.0, 1.15, 1.10, 0, false, 3, false},  // female voice
	    {90, 750, 260, 76, 0.0, 1.155, 1.06, 0, false, 3, false},   // male voice
	    {190, 900, 420, 110, -2.5, 1.0, .96, 0, true, 5, false},    // violin
	    {65, 500, 170, 40, -1.5, 1.0, .94, 0, true, 5, false},      // cello
	    {80, 700, 230, 50, -1.0, 1.0, .94, 70, true, 5, true},      // plucked strings
	    {60, 450, 170, 40, -2.0, 1.0, .94, 70, true, 9, true},      // piano
	    {60, 450, 170, 40, -2.0, 1.0, .94, 0, true, 5, false},      // jazz
	    {60, 1080, 300, 40, -1.5, 1.0, .94, 0, true, 9, false},     // any music
	};
	return M[std::clamp(k, 0, int(kKinds) - 1)];
}

inline double bessel0(double x)
{
	double s = 1, t = 1;
	for (int k = 1; k < 60; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; if (t < 1e-18 * s) break; }
	return s;
}

// linear-phase low pass, Kaiser window 9.5, sum 1; fc in cycles per sample
inline std::vector<double> lowpass(int n, double fc)
{
	std::vector<double> h(n);
	double sum = 0;
	for (int i = 0; i < n; ++i) {
		double t = i - (n - 1) / 2., x = 2 * fc * t, r = n > 1 ? 2. * i / (n - 1) - 1 : 0;
		h[i] = (std::abs(x) < 1e-12 ? 1. : std::sin(kPi * x) / (kPi * x)) * bessel0(9.5 * std::sqrt(std::max(0., 1 - r * r))) / bessel0(9.5);
		sum += h[i];
	}
	for (auto& v : h) v /= sum;
	return h;
}

// the bands of one resolution and the table that makes their shares add up to one
struct Grid {
	std::vector<double> c, w;
	std::vector<float> part;
	int fine;
	explicit Grid(int o) : fine(o == 3 ? 1 : 8)
	{
		double b = 3 * .16 / o;
		if (o == 3) for (int i = 0; i < 8 * o; ++i) c.push_back(60 * std::pow(2., (i - .5) / o));
		else { c.push_back(36.); while (c.back() < 1900) c.push_back(c.back() + 1.45 * std::max(b * c.back(), 7.)); }
		for (double v : c) w.push_back(o == 3 ? b * v : std::max(b * v, 7.));
		part.resize(size_t(4096) * fine);
		for (size_t i = 0; i < part.size(); ++i) {
			double f = double(i) / fine, s = 0;
			for (size_t k = 0; k < c.size(); ++k) { double x = (f - c[k]) / w[k], q = 1 + x * x; s += 1 / (q * q * q * q); }
			part[i] = float(1 / s);
		}
	}
};
inline const Grid& grid(int o)
{
	static const Grid g3(3), g5(5), g9(9);
	return o == 3 ? g3 : o == 5 ? g5 : g9;
}

// share by pitch: the region with soft edges, and separately how far each pitch lies from the turning point of the tilt
struct Shape {
	std::vector<float> edge, oct;
	int fine;
	explicit Shape(int k)
	{
		const Mode& m = mode(k);
		const Grid& g = grid(m.perOct);
		fine = g.fine;
		edge.resize(g.part.size());
		oct.resize(g.part.size());
		const double s8 = std::pow(2., .8), a = std::log2(std::max(m.lo / s8, m.low)), b = std::log2(m.lo), c = std::log2(m.hi), d = std::log2(m.hi * s8);
		for (size_t i = 0; i < edge.size(); ++i) {
			double x = std::log2(std::max(double(i) / fine, 1.)), v = x <= a ? 0 : x < b ? (x - a) / (b - a) : x <= c ? 1 : x < d ? (d - x) / (d - c) : 0;
			edge[i] = float(v * g.part[i]);
			oct[i] = float(std::clamp(x - std::log2(m.turn), -1.5, 1.5) * (std::log(10.) / 20));
		}
	}
};
inline const Shape& shape(int k)
{
	static const Shape s[kKinds] = {Shape(0), Shape(1), Shape(2), Shape(3), Shape(4), Shape(5), Shape(6), Shape(7)};
	return s[std::clamp(k, 0, int(kKinds) - 1)];
}

// atan2 without branches; error below 2e-6 rad
inline double angle(double y, double x)
{
	double ax = std::abs(x), ay = std::abs(y), hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax, z = lo / (hi + 1e-300), s = z * z;
	double r = ((((((((.0028662257 * s - .0161657367) * s + .0429096138) * s - .0752896400) * s + .1065626393) * s - .1420889944) * s + .1999355085) * s - .3333314528) * s + 1.) * z;
	r = ay > ax ? kPi / 2 - r : r;
	r = x < 0 ? kPi - r : r;
	return y < 0 ? -r : r;
}

// a sum over the last n values that cannot drift: it is renewed from exact values once per turn of the ring
struct alignas(64) Turn {
	double c1r[kMaxBands], c1i[kMaxBands], c2r[kMaxBands], c2i[kMaxBands], q1[kMaxBands], q2[kMaxBands];
	double r0r[kMaxBands], r0i[kMaxBands], rr[kMaxBands], ri[kMaxBands], pr[kMaxBands], pi[kMaxBands], pq[kMaxBands], er[kMaxBands], ei[kMaxBands];
	double lim[kMaxBands];
	void clear()
	{
		for (int b = 0; b < kMaxBands; ++b) { c1r[b] = c1i[b] = c2r[b] = c2i[b] = q1[b] = q2[b] = r0i[b] = ri[b] = pr[b] = pi[b] = pq[b] = ei[b] = 0; r0r[b] = rr[b] = er[b] = 1; }
	}
};

// the overtones of one channel, sample by sample at the band rate
class Core {
public:
	// all memory for every kind is taken here, before the sound starts
	void prepare(double bandRate)
	{
		r = bandRate;
		ring.assign(size_t(kMaxBands) * kRing * 2, 0.f);
		soft.assign(size_t(kMaxBands) * kOnset, 0.f);
		select(0);
	}
	void select(int k)
	{
		const Mode& m = mode(k);
		const Grid& g = grid(m.perOct);
		const double s8 = std::pow(2., .8);
		sh = &shape(k);
		rings = m.rings;
		fine = sh->fine;
		n = 0;
		for (size_t i = 0; i < g.c.size() && n < kMaxBands; ++i) {
			if (!(m.lo / s8 < g.c[i] && g.c[i] < m.hi * s8) || g.c[i] > .45 * r) continue;
			const double c = g.c[i], w = g.w[i], a = 2 * kPi * w / r;
			const std::complex<double> p = std::polar(std::exp(-a), 2 * kPi * c / r), z1 = p * (2. / 6), z2 = 4. * p * p * (2. / 6), z3 = p * p * p * (2. / 6);
			cs[n] = c; iw[n] = 1 / w; lo[n] = c / 1.6; hi[n] = c * 1.6; A[n] = a; Pr[n] = p.real(); Pi[n] = p.imag();
			n1r[n] = z1.real(); n1i[n] = z1.imag(); n2r[n] = z2.real(); n2i[n] = z2.imag(); n3r[n] = z3.real(); n3i[n] = z3.imag();
			win[n] = std::min(int(4.4 * r / c), int(kRing));
			++n;
		}
		const double dt = kPiece / r;
		for (int b = 0; b < n; ++b) {
			seek[b] = 1 - std::exp(-dt / std::max(.010, 2. / cs[b]));
			for (int i = 0; i < 2; ++i) t[i].lim[b] = 2 * kPi * dt * std::max(3., .012 * (2 + i) * cs[b]);
		}
		reach = 1 - std::exp(-dt / .005);
		even = 1 - std::exp(-dt / .03);
		wa = m.onset > 0 ? std::clamp(int(m.onset * 1e-3 * r), 1, int(kOnset)) : 0;
		fall = 1 / r / 8.;
		dcStep = 1 - std::exp(-2 * kPi * 5 / r);
		clear();
	}
	void clear()
	{
		for (int b = 0; b < kMaxBands; ++b) { a1r[b] = a1i[b] = a2r[b] = a2i[b] = a3r[b] = a3i[b] = a4r[b] = a4i[b] = zr[b] = zi[b] = sr[b] = si[b] = nr[b] = ni[b] = os[b] = on[b] = 0; pos[b] = 0; pk[b] = -1e9; }
		std::fill(ring.begin(), ring.end(), 0.f);
		std::fill(soft.begin(), soft.end(), 0.f);
		x1 = x2 = x3 = dc = 0; op = 0; k = 0; quiet = 0; empty = true;
		t[0].clear(); t[1].clear();
	}
	// one sample in, the added sound out. tilt: dB per octave; third: share of the third harmonic; tail 0..1; same: keep in step
	double step(double x, double tilt, double third, double tail, bool same)
	{
		if (std::abs(x) < 1e-7) { if (quiet < 9216) ++quiet; else { if (!empty) clear(), quiet = 9216; return 0; } }
		else { quiet = 0; empty = false; }
		alignas(64) double qr[kMaxBands], qi[kMaxBands], dr[kMaxBands], di[kMaxBands], er[kMaxBands], ei[kMaxBands], W[kMaxBands], a[kMaxBands];
		const int N = n;
		for (int b = 0; b < N; ++b) {
			const double v = n1r[b] * x1 + n2r[b] * x2 + n3r[b] * x3, w = n1i[b] * x1 + n2i[b] * x2 + n3i[b] * x3, p = Pr[b], q = Pi[b], g = A[b];
			double u = p * a1r[b] - q * a1i[b] + g * v; a1i[b] = p * a1i[b] + q * a1r[b] + g * w; a1r[b] = u;
			u = p * a2r[b] - q * a2i[b] + g * a1r[b]; a2i[b] = p * a2i[b] + q * a2r[b] + g * a1i[b]; a2r[b] = u;
			u = p * a3r[b] - q * a3i[b] + g * a2r[b]; a3i[b] = p * a3i[b] + q * a3r[b] + g * a2i[b]; a3r[b] = u;
			u = p * a4r[b] - q * a4i[b] + g * a3r[b]; a4i[b] = p * a4i[b] + q * a4r[b] + g * a3i[b]; a4r[b] = u;
			qr[b] = a4r[b] * zr[b] + a4i[b] * zi[b]; qi[b] = a4i[b] * zr[b] - a4r[b] * zi[b]; zr[b] = a4r[b]; zi[b] = a4i[b];
		}
		x3 = x2; x2 = x1; x1 = x;
		for (int b = 0; b < N; ++b) {  // the pitch is measured over 4.4 periods
			float* v = &ring[(size_t(b) * kRing + pos[b]) * 2];
			const float u = float(qr[b]), w = float(qi[b]);
			sr[b] += double(u) - v[0]; si[b] += double(w) - v[1]; nr[b] += u; ni[b] += w; v[0] = u; v[1] = w;
			if (++pos[b] >= win[b]) { pos[b] = 0; sr[b] = nr[b]; si[b] = ni[b]; nr[b] = ni[b] = 0; }
		}
		const double toHz = r / (2 * kPi);
		for (int b = 0; b < N; ++b) {
			double h = angle(si[b], sr[b]) * toHz;
			h = h < lo[b] ? lo[b] : h; h = h > hi[b] ? hi[b] : h; f[b] = h;
			const double y = (h - cs[b]) * iw[b], m2 = 1 + y * y, ur = (1 - y * y) / m2, ui = 2 * y / m2, vr = ur * ur - ui * ui, vi = 2 * ur * ui;
			const double yr = zr[b] * vr - zi[b] * vi, yi = zr[b] * vi + zi[b] * vr, m = std::sqrt(zr[b] * zr[b] + zi[b] * zi[b]), l = m > 1e-9 ? m : 1e-9;
			a[b] = l; W[b] = 1 / (m2 * m2); whole[b] = m2 * m2;
			dr[b] = (yr * yr - yi * yi) / l; di[b] = 2 * yr * yi / l;
			er[b] = (dr[b] * yr - di[b] * yi) / l; ei[b] = (dr[b] * yi + di[b] * yr) / l;
		}
		for (int b = 0; b < N; ++b) { const int i = fine == 1 ? int(f[b]) : int(f[b] * 8 + .5); const float e = sh->edge[i]; W[b] = e > 0 ? W[b] * e * std::exp(tilt * sh->oct[i]) : 0; }
		alignas(64) double o[kMaxBands];
		const bool more = third > .004;
		if (same) {
			const double g = double(k + 1) / kPiece;
			apply(t[0], g, x, dr, di, o);
			if (more) { alignas(64) double o3[kMaxBands]; apply(t[1], g, x, er, ei, o3); for (int b = 0; b < N; ++b) o[b] += third * o3[b]; }
			if (++k >= kPiece) { k = 0; seekStep(t[0]); if (more) seekStep(t[1]); }
		} else for (int b = 0; b < N; ++b) o[b] = dr[b] + (more ? third * er[b] : 0);
		for (int b = 0; b < N; ++b) o[b] *= W[b];
		if (wa) {  // the first 70 ms of a note stay clean
			for (int b = 0; b < N; ++b) {
				float& v = soft[size_t(b) * kOnset + op];
				const float u = float(a[b]);
				os[b] += double(u) - v; on[b] += u; v = u;
			}
			if (++op >= wa) { op = 0; for (int b = 0; b < N; ++b) os[b] = on[b], on[b] = 0; }
			for (int b = 0; b < N; ++b) { const double g = os[b] / wa / a[b]; o[b] *= g < 1 ? g : 1; }
		}
		if (rings) for (int b = 0; b < N; ++b) {  // the overtones fade more slowly than the note, at most eight times stronger than usual
			const double l = std::log(a[b]);
			pk[b] = pk[b] < -1e8 ? l : std::max(pk[b] - fall, l);
			if (tail > 0) o[b] *= std::exp(tail * std::min(pk[b] - l, 2.0794415416798357));
		}
		double s = 0;
		for (int b = 0; b < N; ++b) s += o[b];
		dc += dcStep * (s - dc);  // no direct voltage (below 5 Hz)
		return s - dc;
	}
	int bandCount() const { return n; }

private:
	enum { kRing = 4096, kOnset = 4096 };
	void apply(Turn& u, double g, double x, const double* dr, const double* di, double* o) const
	{
		for (int b = 0; b < n; ++b) {
			const double wr = u.r0r[b] + (u.rr[b] - u.r0r[b]) * g, wi = u.r0i[b] + (u.ri[b] - u.r0i[b]) * g;
			o[b] = dr[b] * wr - di[b] * wi;
			u.pr[b] += x * dr[b]; u.pi[b] -= x * di[b]; u.pq[b] += dr[b] * dr[b] + di[b] * di[b];
		}
	}
	// Fixed to the note, as in a real tube, an overtone takes away nearly as often as it adds. Here it is turned to what the music has
	// at that pitch itself. Where another note close by makes the turn go round evenly, or the music has nothing there, it is not followed.
	void seekStep(Turn& u) const
	{
		double nr2[kMaxBands], ni2[kMaxBands];
		for (int b = 0; b < n; ++b) {
			const double s = seek[b], c0r = u.c2r[b], c0i = u.c2i[b];
			u.c1r[b] += s * (u.pr[b] - u.c1r[b]); u.c1i[b] += s * (u.pi[b] - u.c1i[b]);
			u.c2r[b] += s * (u.c1r[b] - u.c2r[b]); u.c2i[b] += s * (u.c1i[b] - u.c2i[b]);
			double er = u.c2r[b] * c0r + u.c2i[b] * c0i, ei = u.c2i[b] * c0r - u.c2r[b] * c0i;
			const double l = 1 / (std::sqrt(er * er + ei * ei) + 1e-30);
			u.er[b] += even * (er * l - u.er[b]); u.ei[b] += even * (ei * l - u.ei[b]);
			const bool round = std::abs(angle(u.ei[b], u.er[b])) > u.lim[b] && u.er[b] * u.er[b] + u.ei[b] * u.ei[b] > .85 * .85;
			u.q1[b] += s * (u.pq[b] - u.q1[b]); u.q2[b] += s * (u.q1[b] - u.q2[b]);
			const double m = std::sqrt(u.c2r[b] * u.c2r[b] + u.c2i[b] * u.c2i[b]), rm = std::sqrt(u.rr[b] * u.rr[b] + u.ri[b] * u.ri[b]);
			double tr, ti;
			const bool guide = m > .015 * u.q2[b] * whole[b];
			if (guide && round) { const double q = 1 / std::max(rm, .05); tr = u.rr[b] * q; ti = u.ri[b] * q; }
			else if (guide) { const double q = 1 / m; tr = u.c2r[b] * q; ti = u.c2i[b] * q; }
			else {  // nothing to go by: all bands that carry the same note take the direction of the strongest one, otherwise they would cancel each other
				tr = ti = 0;
				for (int j = std::max(0, b - 4); j < std::min(n, b + 5); ++j)
					if (std::abs(f[j] - f[b]) < .015 * f[b] + 1) { tr += u.q2[j] * u.rr[j]; ti += u.q2[j] * u.ri[j]; }
				const double l2 = std::sqrt(tr * tr + ti * ti);
				if (l2 > 1e-30) { tr /= l2; ti /= l2; } else { const double q = 1 / std::max(rm, .05); tr = u.rr[b] * q; ti = u.ri[b] * q; }
			}
			nr2[b] = u.rr[b] + reach * (tr - u.rr[b]); ni2[b] = u.ri[b] + reach * (ti - u.ri[b]);
			u.pr[b] = u.pi[b] = u.pq[b] = 0;
		}
		for (int b = 0; b < n; ++b) { u.r0r[b] = u.rr[b]; u.r0i[b] = u.ri[b]; u.rr[b] = nr2[b]; u.ri[b] = ni2[b]; }
	}
	alignas(64) double f[kMaxBands]{}, whole[kMaxBands]{};   // the pitch in every band, and what the filter took from the note there
	alignas(64) double cs[kMaxBands]{}, iw[kMaxBands]{}, lo[kMaxBands]{}, hi[kMaxBands]{}, A[kMaxBands]{}, Pr[kMaxBands]{}, Pi[kMaxBands]{};
	alignas(64) double n1r[kMaxBands]{}, n1i[kMaxBands]{}, n2r[kMaxBands]{}, n2i[kMaxBands]{}, n3r[kMaxBands]{}, n3i[kMaxBands]{}, seek[kMaxBands]{};
	alignas(64) double a1r[kMaxBands]{}, a1i[kMaxBands]{}, a2r[kMaxBands]{}, a2i[kMaxBands]{}, a3r[kMaxBands]{}, a3i[kMaxBands]{}, a4r[kMaxBands]{}, a4i[kMaxBands]{};
	alignas(64) double zr[kMaxBands]{}, zi[kMaxBands]{}, sr[kMaxBands]{}, si[kMaxBands]{}, nr[kMaxBands]{}, ni[kMaxBands]{}, os[kMaxBands]{}, on[kMaxBands]{}, pk[kMaxBands]{};
	int win[kMaxBands]{}, pos[kMaxBands]{};
	Turn t[2];
	std::vector<float> ring, soft;
	const Shape* sh = nullptr;
	double dc = 0, dcStep = 0, r = 22050, x1 = 0, x2 = 0, x3 = 0, reach = 0, even = 0, fall = 0;
	int n = 0, fine = 1, wa = 0, op = 0, k = 0, quiet = 0;
	bool rings = false, empty = true;
};

struct Settings {
	int kind = Female;
	double amount = 4;    // per cent, 0..12
	double body = 0;      // -5..5: less or more weight on low notes against high ones
	double third = 0;     // per cent of the second harmonic, 0..180
	double follow = 50;   // per cent, -100..100: more share in loud (+) or in soft (-) passages
	double tail = 0;      // per cent, 0..100, plucked strings and piano only
	double press = 0;     // per cent, 0..100: rounds the peaks of the music itself
	int phase = 1;        // 0 minus, 1 in step, 2 plus
	double output = 0;    // dB
	bool only = false;    // hear only what is added
	bool bypass = false;
};

class PureTube {
public:
	static int factor(double fs) { return 1 << std::clamp(int(std::lround(std::log2(fs / 23000))), 0, 6); }   // 44.1 and 48 kHz: 2, 88.2 and 96: 4, 176.4 and 192: 8 ...
	static int latency(double fs) { return 8 * factor(fs); }

	// not to be called while sound is being processed
	void prepare(double sampleRate, int channels)
	{
		fs = sampleRate; ch = std::clamp(channels, 1, 2); D = factor(fs); lat = 8 * D; r = fs / D;
		for (int k = 0; k < kKinds; ++k) shape(k);
		LD = lowpass(8 * D + 1, .416 / D);
		LU = lowpass(8 * D + 1, .48 / D);
		for (auto& v : LU) v *= D;
		for (int c = 0; c < 2; ++c) {
			core[c].prepare(r);
			in[c].assign(LD.size() * 2, 0.); dry[c].assign(size_t(lat), 0.); out[c].assign(size_t(D), 0.); hist[c].assign(10, 0.);
		}
		slow = std::max(1, int(.4 * r)); fast = std::max(1, int(.03 * r));
		energy.assign(size_t(slow), 0.f);
		reset();
	}
	void set(const Settings& s) { now = s; }
	const Settings& get() const { return now; }
	double addedDb() const { return meter; }     // the added sound against the music, for the display
	int latencySamples() const { return lat; }

	void reset()
	{
		kind = std::clamp(now.kind, 0, int(kKinds) - 1);
		phase = now.phase;
		for (int c = 0; c < 2; ++c) {
			core[c].select(kind);
			for (auto* v : {&in[c], &dry[c], &out[c], &hist[c]}) std::fill(v->begin(), v->end(), 0.);
		}
		ip = dp = hp = 0; phaseD = 0; clearLevels();
		gain = target(); tilt = tiltOf(); third = clean(now.third, 0, 180, 0) / 100; tail = clean(now.tail, 0, 100, 0) / 100; foll = clean(now.follow, -100, 100, 0) / 100;
		og = std::pow(10., clean(now.output, -24, 0, 0) / 20); dg = now.only && !now.bypass ? 0 : 1; if (now.bypass) { gain = 0; og = 1; } fade = 1; swap = false;
		avg = avgT = 0; past = kRef; pe = pt = p3 = p4 = pk = 0; pg = pg0 = 1; pref = -22; have = false; pe2 = py2 = 0; pn = 0; pk0 = pk1 = 0;
		ha = hb = hp5 = 0; hk0 = hk = 1; he = hf = 0; hn = 0; md = ma = 0; meter = -120;
	}

	template <class T> void process(const T* const* x, T* const* y, int count)
	{
		const double up = std::exp(-1 / (.008 * fs)), gT = now.bypass ? 0 : target(), oT = now.bypass ? 1 : std::pow(10., clean(now.output, -24, 0, 0) / 20), dT = now.only && !now.bypass ? 0 : 1;
		const double tiltT = tiltOf(), thirdT = clean(now.third, 0, 180, 0) / 100, tailT = clean(now.tail, 0, 100, 0) / 100, follT = clean(now.follow, -100, 100, 0) / 100, pressT = now.bypass ? 0 : clean(now.press, 0, 100, 0);
		const double slowUp = std::exp(-D / (.015 * fs)), most = tailT <= 0 ? .9 : 1.8, step = 1 / (.012 * fs);
		if (std::clamp(now.kind, 0, int(kKinds) - 1) != kind || (now.phase == 1) != (phase == 1)) swap = true;
		else { swap = false; phase = now.phase; }
		const int tp = 8 * D, L = int(LD.size()), PN = kControl * D;
		const double a1 = 1 - std::exp(-tp / fs / .046), f5 = std::exp(-tp / fs / .5), f1 = std::exp(-tp / fs / .1);
		for (int i = 0; i < count; ++i) {
			double v[2], d[2], a[2];
			for (int c = 0; c < ch; ++c) { v[c] = double(x[c][i]); if (!(std::abs(v[c]) < 1e6)) v[c] = 0; }   // broken numbers from outside never get into the memories
			if (ch < 2) v[1] = v[0];
			const bool apart = ch > 1 && mode(kind).apart;
			const double w[2] = {apart ? v[0] : ch > 1 ? .5 * (v[0] + v[1]) : v[0], v[1]};
			for (int c = 0; c < (apart ? 2 : 1); ++c) in[c][ip] = in[c][ip + L] = w[c];
			if (++ip >= L) ip = 0;
			if (++phaseD >= D) {
				phaseD = 0;
				tilt = tiltT + (tilt - tiltT) * slowUp; third = thirdT + (third - thirdT) * slowUp; tail = tailT <= 0 && tail < .002 ? 0 : tailT + (tail - tailT) * slowUp; foll = follT + (foll - follT) * slowUp;
				double m[2] = {0, 0}, e = 0;
				const int cc = apart ? 2 : 1;
				for (int c = 0; c < cc; ++c) { const double* p = &in[c][ip]; double s = 0; for (int j = 0; j < L; ++j) s += p[j] * LD[j]; m[c] = s; e += s * s; }
				const double b = breath(e / cc);
				for (int c = 0; c < cc; ++c) {
					double o = core[c].step(m[c], tilt, third, tail, phase == 1) * b;
					if (!(std::abs(o) < 1e6)) { core[c].clear(); o = 0; }
					hist[c][hp] = o;
				}
				for (int c = 0; c < cc; ++c)
					for (int j = 0; j < D; ++j) { double s = 0; for (int q = 0; q * D + j < int(LU.size()); ++q) s += hist[c][(hp + 10 - q) % 10] * LU[q * D + j]; out[c][j] = s; }
				hp = (hp + 1) % 10;
			}
			// the upsampled overtones; the queue starts D - 1 samples late, exactly like the delay of the music
			for (int c = 0; c < 2; ++c) a[c] = out[apart ? c : 0][phaseD];
			for (int c = 0; c < ch; ++c) { d[c] = dry[c][dp]; dry[c][dp] = v[c]; }
			if (ch < 2) d[1] = d[0];
			if (++dp >= lat) dp = 0;
			if (pressT >= .5 || pk0 > 0 || pk1 > 0) press(d, pressT, PN); else have = false;
			// another instrument or another way to keep in step: the overtones fade out, change, and come back
			if (swap) { fade -= step; if (fade <= 0) { fade = 0; change(); } } else if (fade < 1) fade = std::min(1., fade + step);
			gain = gT + (gain - gT) * up; if (std::abs(gain - gT) < 1e-7) gain = gT;
			og = oT + (og - oT) * up; if (std::abs(og - oT) < 1e-7) og = oT;
			dg = dT + (dg - dT) * up; if (std::abs(dg - dT) < 1e-6) dg = dT;
			const double h = gain * fade; a[0] *= h; a[1] *= h;
			// the added sound never gets louder than .9 times the music (46 ms)
			he += d[0] * d[0] + d[1] * d[1]; hf += a[0] * a[0] + a[1] * a[1];
			const double k = hk >= 1 && hk0 >= 1 ? 1 : hk0 + (hk - hk0) * (hn + 1) / tp;
			if (++hn >= tp) {
				hn = 0; ha += a1 * (he / (2 * tp) - ha); hb += a1 * (hf / (2 * tp) - hb); he = hf = 0;
				hp5 = std::max(std::sqrt(ha), hp5 * f5);
				hk0 = hk; hk = std::min({(most * hp5 + 1e-6) / std::max(std::sqrt(hb), 1e-6), 1 - (1 - hk) * f1, 1.});
				md += .02 * (ha - md); ma += .02 * (hb - ma); meter = md > 1e-9 ? 10 * std::log10(std::max(ma, 1e-14) / md) : -120;
			}
			for (int c = 0; c < ch; ++c) y[c][i] = T((d[c] * dg + a[c] * k) * og);
		}
	}

private:
	static constexpr double kRef = 0.063095734448019325;   // -24 dB: the level that counts as normal
	static double clean(double v, double lo, double hi, double other) { return std::isfinite(v) ? std::min(hi, std::max(lo, v)) : other; }
	double tiltOf() const { return mode(kind).tilt + .8 * clean(now.body, -5, 5, 0); }
	double target() const
	{
		const Mode& m = mode(kind);
		const double t3 = clean(now.third, 0, 180, 0) / 100, f = clean(now.follow, -100, 100, 0) / 100, b = clean(now.body, -5, 5, 0);
		return clean(now.amount, 0, 12, 0) / 100 * std::min(1., std::sqrt(1.36 / (1 + t3 * t3))) * (f >= .5 ? m.shareB : m.share + (m.shareB - m.share) * std::max(0., 2 * f)) * std::pow(1.26, std::min(b, 0.) / 5) * (now.phase == 0 ? -1 : 1);
	}
	void clearLevels() { std::fill(energy.begin(), energy.end(), 0.f); ep = 0; es = en = 0; fs2 = fn = 0; fp = 0; bn = 0; be = 0; }
	void change()
	{
		kind = std::clamp(now.kind, 0, int(kKinds) - 1); phase = now.phase; swap = false;
		for (auto& c : core) c.select(kind);
		for (int c = 0; c < 2; ++c) { std::fill(in[c].begin(), in[c].end(), 0.); std::fill(out[c].begin(), out[c].end(), 0.); std::fill(hist[c].begin(), hist[c].end(), 0.); }
		clearLevels(); tilt = tiltOf(); gain = 0;
	}
	// e: energy of this sample at the band rate; the factor for soft and loud passages
	double breath(double e)
	{
		const float u = float(e);
		const int j = (ep + slow - fast) % slow;
		fs2 += double(u) - energy[size_t(j)]; fn += u;
		es += double(u) - energy[size_t(ep)]; en += u; energy[size_t(ep)] = u;
		if (++ep >= slow) { ep = 0; es = en; en = 0; }
		if (++fp >= fast) { fp = 0; fs2 = fn; fn = 0; }
		be += e;
		const double r_ = foll, before = past;
		if (++bn >= kControl) {
			const double m = be / kControl, a = kControl / r; bn = 0; be = 0;
			if (m > 1e-6) { avgT = std::min(20., avgT + a); avg += a / avgT * (m - avg); }
			past = avgT > 0 ? std::max(std::sqrt(avg), 1e-4) : kRef;
		}
		if (std::abs(r_) < .005) return 1;
		const double lv = std::max(0., es / slow);
		if (r_ > 0) { const double q = std::sqrt(lv), z = std::max(1., 2 * r_); return std::clamp(std::pow(q / kRef, r_), std::pow(.33, z), 1.6 * std::pow(1.6, z - 1)); }
		const double q = std::max({std::sqrt(lv), .7 * std::sqrt(std::max(0., fs2 / fast)), 1e-7});   // a loud beginning takes the extra share away at once
		return std::clamp(std::pow(q / before, r_), .25, 2.5);
	}
	// rounds the peaks of the music itself, like a tube near its limit: z / sqrt(1 + (z / T)^2). T lies 22 dB (light) to 12 dB (most)
	// above the average level of the last 20 s; what it takes from the loudness is given back slowly
	void press(double* d, double v, int PN)
	{
		if (!have) { have = true; pn = 0; pe = pt = 0; pref = -22; p3 = p4 = 0; pk0 = 0; pg0 = pg = 1; pe2 = py2 = 0; pk1 = v >= .5 ? std::pow(10., -(pref + 24 - .14 * v) / 20) : 0; }
		const double g = double(pn + 1) / PN, k = pk0 + (pk1 - pk0) * g, q = pg0 + (pg - pg0) * g;
		for (int c = 0; c < 2; ++c) { const double z = d[c] * k, y = d[c] / std::sqrt(1 + z * z); pe2 += d[c] * d[c]; py2 += y * y; d[c] = y * q; }
		if (++pn < PN) return;
		const double E = pe2 / (2 * PN), Y = py2 / (2 * PN), a = PN / fs, b = 1 - std::exp(-a / 3);
		pn = 0; pe2 = py2 = 0;
		if (E > 1e-6) { pt = std::min(20., pt + a); pe += a / pt * (E - pe); }
		const double ref = pt >= 3 ? 10 * std::log10(pe) : -22;
		pref += (1 - std::exp(-a / 2)) * (ref - pref);
		pk0 = pk1; pk1 = v >= .5 ? std::pow(10., -(pref + 24 - .14 * v) / 20) : 0;
		p3 += b * (E - p3); p4 += b * (Y - p4);
		pg0 = pg; pg = p4 > 1e-9 && v >= .5 ? std::min(1.3, std::sqrt(p3 / p4)) : 1;
	}

	Settings now;
	Core core[2];
	std::vector<double> LD, LU, in[2], dry[2], out[2], hist[2];
	std::vector<float> energy;
	double fs = 44100, r = 22050, gain = 0, tilt = 0, third = 0, tail = 0, foll = 0, og = 1, dg = 1, fade = 1;
	double es = 0, en = 0, fs2 = 0, fn = 0, be = 0, avg = 0, avgT = 0, past = kRef;
	double pe = 0, pt = 0, p3 = 0, p4 = 0, pk = 0, pg = 1, pg0 = 1, pref = -22, pe2 = 0, py2 = 0, pk0 = 0, pk1 = 0;
	double ha = 0, hb = 0, hp5 = 0, hk0 = 1, hk = 1, he = 0, hf = 0, md = 0, ma = 0, meter = -120;
	int ch = 2, D = 2, lat = 16, kind = 0, phase = 1, ip = 0, dp = 0, hp = 0, phaseD = 0, slow = 1, fast = 1, ep = 0, fp = 0, bn = 0, pn = 0, hn = 0;
	bool swap = false, have = false;
};

}  // namespace puretube
