// Meowdulator sound engine. No JUCE, no allocation after prepare(), same code in the plugin and on the web page.
#pragma once
#include <chrono>
#include "Params.h"
#include "Fx.h"
#include "Project.h"
#include <array>
#include <memory>
namespace meowd
{
constexpr int CB = 16, MAXV = 800, COMBS = 576, TS = 2048, MIPS = 11, NW = 30;   // NW band-limited tables
constexpr int W_NOISE = 100, W_PNOISE = 101, W_PINK = 102;
inline int waveSlot (int w) { return w < 16 ? w : w == 16 ? W_NOISE : w == 17 ? W_PNOISE : w == 23 ? W_PINK : w > 23 ? w - 3 : w - 2; }   // list position to table
constexpr float TAU = 6.283185307f;
inline float clampf (float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline void vowelAt (float cut, float* fr, float* am)   // OO OH AH EH EE along the cutoff
{
    static const float F[5][3] = { { 300, 870, 2240 }, { 400, 800, 2600 }, { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 } }, A[5][3] = { { 1, .32f, .1f }, { 1, .4f, .126f }, { 1, .56f, .18f }, { 1, .5f, .2f }, { 1, .4f, .16f } };
    const float x = clampf (cut, 0, 1) * 4; const int i = std::min (3, (int) x); const float t = x - i; for (int q = 0; q < 3; ++q) { fr[q] = F[i][q] * std::pow (F[i + 1][q] / F[i][q], t); am[q] = A[i][q] + (A[i + 1][q] - A[i][q]) * t; }
}
inline float ftanh (float x) { x = clampf (x, -3.f, 3.f); const float q = x * x; return x * (27.f + q) / (27.f + 9.f * q); }
inline float exp2f_ (float x) { return std::exp2 (x); }

// Band-limited waves: 16 shapes, 11 octave levels each.
struct Tables
{
    std::vector<float> d; float sine[4097];
    const float* w (int wave, int mip) const { return d.data() + (size_t) ((wave * MIPS + mip) * (TS + 1)); }
    Tables() : d ((size_t) (NW * MIPS * (TS + 1)))
    {
        for (int i = 0; i <= 4096; ++i) sine[i] = std::sin (TAU * i / 4096);
        constexpr int H = 512; std::vector<double> s (H + 1), c (H + 1);
        std::vector<double> sn (TS); for (int i = 0; i < TS; ++i) sn[(size_t) i] = std::sin (6.283185307179586 * i / TS);
        for (int wv = 0; wv < NW; ++wv)
        {
            std::fill (s.begin(), s.end(), 0.0); std::fill (c.begin(), c.end(), 0.0);
            auto set = [&] (std::initializer_list<std::pair<int, double>> l) { for (auto& q : l) s[(size_t) q.first] = q.second; };
            auto formant = [&] (std::initializer_list<std::array<double, 3>> fm) { for (int h = 1; h <= 40; ++h) { double a = 0; for (auto& q : fm) { const double z = (h - q[0]) / q[1]; a += q[2] * std::exp (-z * z); } s[(size_t) h] = (a + .06) / std::sqrt ((double) h); } };
            const double pi = 3.14159265358979;
            switch (wv)
            {
                case 1: for (int h = 1; h <= H; h += 2) s[(size_t) h] = ((h / 2) % 2 ? -1 : 1) * 8 / (pi * pi * h * h); break;
                case 2: for (int h = 1; h <= H; ++h) s[(size_t) h] = 2 / (pi * h); break;
                case 3: for (int h = 1; h <= H; h += 2) s[(size_t) h] = 4 / (pi * h); break;
                case 4: for (int h = 1; h <= H; ++h) { const double a = 2 / (pi * h) * std::sin (pi * h * .25); s[(size_t) h] = 2 * a * std::sin (pi * h * .25); c[(size_t) h] = 2 * a * std::cos (pi * h * .25); } break;
                case 5: s[1] = 1; for (int h = 2; h <= H; h += 2) c[(size_t) h] = -4 / (pi * (h * h - 1.0)); break;
                case 6: for (int h = 1; h <= H; ++h) c[(size_t) h] = -8 / (pi * (4.0 * h * h - 1)); break;
                case 7: set ({ { 1, 1 }, { 2, .8 }, { 3, .55 }, { 4, .5 }, { 6, .35 }, { 8, .3 }, { 10, .12 }, { 12, .12 }, { 16, .12 } }); break;
                case 8: set ({ { 1, 1 }, { 3, .5 }, { 5, .3 }, { 7, .12 }, { 9, .05 } }); break;
                case 9: set ({ { 1, 1 }, { 4, .6 }, { 7, .4 }, { 11, .3 }, { 15, .18 }, { 22, .1 } }); break;
                case 10: set ({ { 1, .8 }, { 5, .5 }, { 9, .45 }, { 13, .3 }, { 17, .2 }, { 25, .12 } }); break;
                case 11: formant ({ { 1, 1.2, .8 }, { 4, 1.5, 1 }, { 6, 1.5, .6 }, { 14, 2.5, .35 } }); break;
                case 12: formant ({ { 1, 1, 1 }, { 3, 1.2, .5 }, { 9, 2, .75 }, { 13, 2, .4 } }); break;
                case 13: for (int h = 1; h <= 5; ++h) s[(size_t) h] = 1.0 / h; break;
                case 14: set ({ { 1, 1 }, { 3, .333 }, { 5, .2 } }); break;
                case 16: set ({ { 1, 1 }, { 2, 1 } }); break;
                case 17: set ({ { 2, 1 }, { 3, .9 } }); break;
                case 18: for (int h = 1; h <= H; ++h) { const double a = 2 / (pi * h) * std::sin (pi * h * .125); s[(size_t) h] = 2 * a * std::sin (pi * h * .125); c[(size_t) h] = 2 * a * std::cos (pi * h * .125); } break;
                case 19: formant ({ { 1, 1, 1 }, { 2, .9, .7 }, { 4, 1.2, .25 }, { 11, 2, .12 } }); break;
                case 20: for (int h = 1; h <= H; ++h) { double a = 0, b = 0; for (int i = 0; i < 512; ++i) { const double x = i / 512.0, y = x < .25 ? std::sin (2 * pi * x) : x > .5 && x < .75 ? -std::sin (2 * pi * (x - .5)) : 0; a += y * std::sin (2 * pi * h * x); b += y * std::cos (2 * pi * h * x); } if (h < 200) { s[(size_t) h] = a / 256; c[(size_t) h] = b / 256; } } break;
                case 21: case 22: case 23: case 24: case 25: case 26:   // the shapes of the classic four operator rack synth, drawn after its manual: W2 W4 W5 W6 W7 W8
                {
                    auto pinch = [&] (double x) { x -= std::floor (x); const double y = x < .5 ? x : x - .5, z = 1 - std::cos (2 * pi * (y < .25 ? y : .5 - y)); return x < .5 ? z : -z; }; constexpr int M = 4096;
                    std::vector<double> t (M); for (int i = 0; i < M; ++i) { const double x = (i + .5) / M, q = x < .5; t[(size_t) i] = wv == 21 ? pinch (x) : wv == 22 ? q * pinch (x) : wv == 23 ? q * std::sin (4 * pi * x) : wv == 24 ? q * pinch (2 * x) : wv == 25 ? q * std::fabs (std::sin (4 * pi * x)) : q * std::fabs (pinch (2 * x)); }
                    for (int h = 1; h < 200; ++h) { double a = 0, b = 0; for (int i = 0; i < M; ++i) { const double z = 2 * pi * h * (i + .5) / M; a += t[(size_t) i] * std::sin (z); b += t[(size_t) i] * std::cos (z); } s[(size_t) h] = a * 2 / M; c[(size_t) h] = b * 2 / M; } break;
                }
                case 27: for (int h = 1; h <= H; h += 2) s[(size_t) h] = 32 / (pi * pi * pi * h * h * (double) h); break;   // two parabolas, softer than a triangle
                case 28: for (int h = 1; h < 64; h += 2) { double a = 0; for (int i = 0; i < 2048; ++i) { const double z = 2 * pi * (i + .5) / 2048; a += std::sin (2.6 * std::sin (z)) * std::sin (h * z); } s[(size_t) h] = a / 1024; } break;
                case 29: set ({ { 1, 1 }, { 2, .25 }, { 3, .75 }, { 4, .3 }, { 5, .55 }, { 7, .12 } }); break;
                default: s[1] = 1; break;
            }
            double norm = 1;
            for (int m = 0; m < MIPS; ++m)
            {
                float* o = d.data() + (size_t) ((wv * MIPS + m) * (TS + 1)); const int top = std::max (1, H >> m); double pk = 0;
                std::vector<double> acc (TS, 0.0);
                for (int h = 1; h <= top; ++h)
                {
                    const double a = s[(size_t) h], b = c[(size_t) h]; if (a == 0 && b == 0) continue;
                    const double lz = h <= 16 || wv >= 7 ? 1 : std::cos (1.2 * h / top) ;   // soft edge on the top harmonics, less ringing
                    for (int i = 0; i < TS; ++i) acc[(size_t) i] += lz * (a * sn[(size_t) ((h * i) & (TS - 1))] + b * sn[(size_t) ((h * i + TS / 4) & (TS - 1))]);
                }
                if (wv == 15) for (auto& x : acc) x = std::round (x * 24) / 24;
                if (m == 0) { for (double x : acc) pk = std::max (pk, std::fabs (x)); norm = wv > 20 && wv < 27 ? 1 : wv == 2 || wv == 3 || wv == 4 || wv == 18 ? .9 : 1 / std::max (.001, pk); }
                for (int i = 0; i < TS; ++i) o[i] = (float) (acc[(size_t) i] * norm); o[TS] = o[0];
            }
        }
    }
};
inline const Tables& tables() { static const Tables t; return t; }

struct Rng { uint32_t s = 0x1234567; float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * 5.9604645e-8f; } float bi() { return uni() * 2 - 1; } };

// Delay, attack, decay to break, slope to sustain, release. Always continues from the current level.
struct Env
{
    int st = 0; float v = 0, from = 0, pr = 0;   // 0 idle, 1 delay, 2 attack, 3 decay, 4 slope, 5 sustain, 6 release
    void on() { st = 1; pr = 0; from = v; }
    void off() { if (st && st != 6) { st = 6; pr = 0; from = v; } }
    bool idle() const { return st == 0; }
    static float shape (float x, float k) { return k < .02f ? x : (1 - std::exp (-k * x)) / (1 - std::exp (-k)); }
    float run (float dt, float dl, float a, float d, float b, float sl, float s, float r, float k, bool loop, bool dec = false)
    {
        if (dec) { const float to = st == 3 ? b : st == 4 ? s : 0; k = from > to ? clampf (std::log (std::max (from, 1e-4f) / std::max (to, 1e-4f)), .01f, 9.2f) : 1.2f; }   // even fall in dB
        auto go = [&] (float T, float to, float kk, int nx) { pr += dt / std::max (T, .0005f); if (pr >= 1) { v = to; from = v; pr = 0; st = nx; } else v = from + (to - from) * shape (pr, kk); };
        switch (st)
        {
            case 1: if (dl <= .0011f) { st = 2; pr = 0; go (a, 1, 1.2f, 3); } else { pr += dt / dl; v = from * std::max (0.f, 1 - pr * 4); if (pr >= 1) { st = 2; pr = 0; from = v; } } break;
            case 2: go (a, 1, 1.2f, 3); break;
            case 3: go (d, b, k, 4); break;
            case 4: go (sl, s, k, loop ? 2 : 5); break;
            case 5: v += (s - v) * std::min (1.f, dt * 80); break;
            case 6: go (r, 0, dec ? k : std::max (k, 1.f), 0); break;
            default: v = 0;
        }
        return v;
    }
};

struct OpState { uint32_t ph = 0; float y = 0, y1 = 0, a = 0, s1 = 0, s2 = 0, lp = 0, hold = 0, hp = 1, nz = 0; int w = 0; float* comb = nullptr; uint32_t lastPh = 0; float hold2 = 0, s1p = 0, s2p = 0, s3p = 0; struct Fold { float x0 = 0, x1 = 0, x2 = 0, x3 = 0, px = 0, h[12] {}; } fd; };

struct OpCtl   // per control block, constant or ramped
{
    int mode, wave, ty; uint32_t inc; float bend, slopeA, slopeB, mipF; const float* t0; const float* t1; float a0, da; float mA, mB, g, k, gr, oG, oL, oR, len, bias, dry, lpk, mx; int nIn; int src[6]; float r0[6], dr[6]; bool use;
};

struct Voice
{
    bool active = false, held = false, sus = false; float fade = 1, fadeT = 1; int note = 60; float vel = 1, rnd = 0, uPos = 0; uint32_t age = 0;
    float pitch = 60, driftV = 0, driftT = 0, amp = 0, pL = 1, pR = 1; Env oe[OPS], ge[3]; float lph[3] {}, lval[3] {}, lrnd[3] {}, lnew[3] {}, lage = 0; bool ldone[3] {};
    OpState o[OPS]; float rs[36] {}; bool fresh = true; float z[2][6] {}, fg = 0, fk = 0, vg[3] {}; int ch = 0; float acc = 0, accS = 0; bool sl = false; float mb = 0, mp = 0, ms = 0; float lv[OPS] {}; float bendS = 0; float hs[2][2] {}, hw = -1, dr[20] {}, dcT = 0, dcV = 0, dk = -1, dE[6] {}, dP[6] {};
};

struct Live { float scope[2048] {}, side[2048] {}, eqA[4096] {}, eqB[4096] {}, eqd[EQB] {}, mbLv[4] {}, mbLim[4] {}; int sw = 0, ew = 0; float demoAt = -1; float lev[OPS] {}, eg[3] {}, lfo[3] {}, lanes[LANES] {}, pkL = 0, pkR = 0, cut = 0; int voices = 0, step = -1; float opGR = 0, limGR = 0, dmGR[4] {}, safeGR = 0; float hz = 130.8f; uint32_t noteCount = 0; float bend = 0, wheel = 0; };

class Engine
{
public:
    float p[NP]; Live live;
    Engine() { Patch q; std::copy (q.p, q.p + NP, p); std::copy (p, p + NP, sm); std::fill (secK, secK + NP, -9.f); }
    int latency() const { return fxr.latency() + 16 + (int) safe.la + 6; }

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate; combLen = 1; while (combLen < (int) (sr * 4 / 22)) combLen *= 2;
        comb.assign ((size_t) combLen * COMBS, 0.f); combFree.clear(); combFree.reserve (COMBS); for (int i = COMBS; --i >= 0;) combFree.push_back (comb.data() + (size_t) i * combLen); top = 0;
        for (auto& v : vo) v = Voice();
        mbInit = false; dcx[0] = dcx[1] = dcy[0] = dcy[1] = 0; safe.reset (sampleRate); riffs(); for (auto& x : xg) x = 1; fxr.reset (sampleRate); fxr.run (warmL, warmR, CB, fp, 120); fxr.snapFx = true; tables(); fpos = CB; std::copy (p, p + NP, sm);
        // half band low-pass for the 2x steps (Kaiser window)
        double sum = 0; for (int i = 0; i < HB; ++i) { const double x = i - (HB - 1) / 2.0, w = 2 * x / (HB - 1); const double si = x == 0 ? .5 : std::sin (1.5707963267949 * x) / (3.14159265358979 * x); hb[i] = (float) (si * bes (8 * std::sqrt (1 - w * w)) / bes (8)); sum += hb[i]; }
        for (auto& x : hb) x = (float) (x / sum);
        std::memset (dz, 0, sizeof dz); dw[0] = dw[1] = 0; panic();
    }
    void panic() { for (auto& v : used()) { v.active = false; for (int i = 0; i < OPS; ++i) v.o[i].a = 0; } keys.clear(); down.clear(); latched.clear(); pedal = false; offs = 0; demoN = 0; demoK = 0; pend = -1; monoNote = -1; dcl[0] = dcl[1] = lastS[0] = lastS[1] = 0; heal[0] = heal[1] = {}; slArm = -1; chSeen = 0; for (int i = 0; i < 17; ++i) cb[i] = cp[i] = cs[i] = 0; }

    // ----- playing -----
    void jump()   // the knobs were just swapped for another whole sound: no click, held keys go on in the new one
    {
        K h[90]; int n = 0; for (auto& k : down) if (n < 60) h[n++] = k; if (! wasRun) for (auto& v : used()) if (v.active && (v.held || v.sus) && v.fadeT == 1 && n < 84) { bool has = false; for (int i = 0; i < n; ++i) has |= h[i].n == v.note && h[i].ch == v.ch; if (! has) h[n++] = { v.note, v.vel, v.ch }; }
        for (int i = 0; i < NP; ++i) if ((i < P_FX || i >= P_FX + FXN) && i < P_DHP) sm[i] = p[i];   /* the effects glide over as if their knobs moved */ dcl[0] = lastS[0]; dcl[1] = lastS[1]; heal[0].hit = heal[1].hit = true; for (auto& v : used()) { v.active = false; for (int i = 0; i < OPS; ++i) v.o[i].a = 0; } monoStack.clear(); offs = 0; slArm = -1;
        if (running()) { arpI = 0; lastStep = -1000000; pend = -1; if (! hostPlay) pos = 0; } else for (int i = 0; i < n; ++i) { chNow = h[i].ch; playNote (h[i].n, h[i].v); } chNow = 0;
    }
    void setTempo (double b) { if (b > 10 && b < 500) bpm = b; }
    void setHost (bool playing, double ppq) { hostPlay = playing; if (playing) { if (std::fabs (ppq - pos) > .02) { pos = ppq; lastStep = -1000000; } } }
    void noteOn (int n, float v)
    {
        live.noteCount++; fxr.noteRst = true;
        if (! running()) { if (down.size() < 60) { for (size_t i = 0; i < down.size(); ++i) if (down[i].n == n && down[i].ch == chNow) { down.erase (down.begin() + (long) i); break; } down.push_back ({ n, v, chNow }); } playNote (n, v); return; }
        if (latchOn() && down.empty()) latched.clear();
        const bool first = keyset().empty(); down.push_back ({ n, v, chNow }); if (latchOn()) { bool has = false; for (auto& k : latched) has |= k.n == n; if (! has && latched.size() < 32) latched.push_back ({ n, v }); }
        if (first) { arpI = 0; if (! hostPlay) { pos = 0; } lastStep = -1000000; }
    }
    void noteOff (int n) { for (size_t i = 0; i < down.size(); ++i) if (down[i].n == n) { down.erase (down.begin() + (long) i); break; } stopNote (n); }
    void sustain (bool on) { pedal = on; if (! on) for (auto& v : used()) if (v.active && v.sus) { v.sus = false; release (v); } }
    void wheel (float x) { mw = x; } void touch (float x) { at = x; } void bend (float x) { bnd = x; }

    // little riffs of our own to try a sound with; they never touch the sound itself
    void demo (int kind) { for (int i = 0; i < demoN; ++i) noteOff (demoOn[i].n); demoN = 0; demoK = kind; demoPos = 0; }
    void setMel (int k, const Riff* r, int n) { if (k < 0 || k >= MELS) return; melN[k] = std::min (n, MELN); for (int i = 0; i < melN[k]; ++i) mel[k][i] = r[i]; }
    int demoKind() const { return demoK; }

    // events: timed inside the block, applied at 16 sample steps
    struct Ev { int t; uint8_t type; int a; float v; int ch = 0; };   // 0 off, 1 on, 2 pedal, 3 wheel, 4 touch, 5 bend, 6 panic, 7 slide, 8 controller setup
    // with MPE on, channels 2 to 16 each carry one finger: its bend, pressure and slide stay with its own note
    int chNow = 0; float cb[17] {}, cp[17] {}, cs[17] {}; bool mpeAuto = false; uint32_t chSeen = 0; float autoR = 48; int rpM[17] {}, rpL[17] {};   // Auto: two fingers on two channels of their own, or the controller says so
    bool mpeOn() const { const int m = (int) p[P_MPE]; return m >= 2 || (m == 0 && mpeAuto); } float mpeRange() const { static const float r[5] = { 0, 0, 24, 48, 96 }; const int m = (int) clampf (p[P_MPE], 0, 4); return m ? r[m] : mpeAuto ? autoR : 0; }
    void sawMpe() { if (! mpeAuto) { mpeAuto = true; if ((int) p[P_MPE] == 0) { bnd = 0; at = 0; } } }
    void rpn (int ch, int cc, int x) { if (ch < 1 || ch > 16) return; if (cc == 101) rpM[ch] = x; else if (cc == 100) rpL[ch] = x; else if (cc == 6 && rpM[ch] == 0) { if (rpL[ch] == 6 && (ch == 1 || ch == 16)) { if (x > 0) sawMpe(); else mpeAuto = false; } else if (rpL[ch] == 0 && ch > 1 && ch < 16 && x > 0 && x <= 96) autoR = (float) x; } }
    void apply (const Ev& e) { if (e.type == 8) { rpn (e.ch, e.a, (int) e.v); return; } const bool mem = e.ch >= 2 && e.ch <= 16; if (mem && e.type == 1) { chSeen |= 1u << e.ch; if (chSeen & (chSeen - 1)) sawMpe(); } if (mem && e.type == 4) cp[e.ch] = e.v; if (mem && e.type == 5) cb[e.ch] = e.v;
        const int c = mem && mpeOn() ? e.ch : 0; if (c && (e.type == 4 || e.type == 5)) return; if (e.type == 7) { cs[c] = e.v; return; } chNow = c; struct Back { int& x; ~Back() { x = 0; } } back { chNow }; switch (e.type) { case 0: noteOff (e.a); break; case 1: noteOn (e.a, e.v); break; case 2: sustain (e.v > .5f); break; case 3: wheel (e.v); break; case 4: touch (e.v); break; case 5: bend (e.v); break; default: panic(); } }

    bool guard = false; float load = 0;   // guard: only for live playing, never while a DAW exports
    void render (float* L, float* R, int n, const Ev* ev = nullptr, int ne = 0)
    {
        const auto t0 = guard ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point(); int e = 0; float pl = 0, pr = 0;
        for (int i = 0; i < n; ++i)
        {
            if (fpos == CB) { while (e < ne && ev[e].t <= i) apply (ev[e++]); block(); fpos = 0; }
            L[i] = (float) outL[fpos]; R[i] = (float) outR[fpos]; ++fpos; pl = std::max (pl, std::fabs (L[i])); pr = std::max (pr, std::fabs (R[i]));
            live.scope[live.sw] = .5f * (L[i] + R[i]); live.side[live.sw] = .5f * (L[i] - R[i]); live.sw = (live.sw + 1) & 2047;
        }
        while (e < ne) apply (ev[e++]);
        live.pkL = std::max (live.pkL, pl); live.pkR = std::max (live.pkR, pr); live.bend = bnd; live.wheel = mw;
        if (guard && n > 0)   // the computer cannot keep up: let the oldest fading notes go before the sound breaks up
        {
            const float len = n / sr; load += (std::chrono::duration<float> (std::chrono::steady_clock::now() - t0).count() / len - load) * std::min (1.f, len / .06f);
            if (load > .8f) for (int k = 0, c = std::max (2, live.voices / 24); k < c; ++k) { Voice* q = nullptr; for (auto& v : used()) if (v.active && v.fadeT == 1 && (! q || (v.held != q->held ? ! v.held : v.age < q->age))) q = &v; if (! q || live.voices <= 32) break; q->fadeT = 0; }
        }
    }

    // One cycle of every operator with all envelopes fully up: what the window draws.
    static void preview (const float* p, float out[OPS][256], float mix[256])
    {
        static std::unique_ptr<Engine> e; if (! e) { e = std::make_unique<Engine>(); e->prepare (128 * 130.0);   // two cycles in 256 samples
        }
        Engine& x = *e; std::copy (p, p + NP, x.p); std::copy (p, p + NP, x.sm);
        x.p[P_PLAY] = 0; x.p[P_DRIFT] = 0; x.p[P_UNI] = 1; x.p[P_L1P] = 0; x.p[P_OCT] = 0; x.p[P_TUNE] = 0; x.p[P_PENV] = 0; x.p[P_QUAL] = 0; x.p[P_PHASE] = 0; x.p[P_GLIDE] = 0; x.p[P_GATK] = 0; x.p[P_GDEC] = 0; x.p[P_FON] = 0; x.p[P_TRANS] = 0; for (int s = 0; s < SLOTS; ++s) x.p[mat (s, 0)] = 0;
        for (int i = 0; i < OPS; ++i) { x.p[op (i, oDly)] = 0; x.p[op (i, oAtt)] = 0; x.p[op (i, oBrk)] = 1; x.p[op (i, oSus)] = 1; x.p[op (i, oVel)] = 0; x.p[op (i, oKey)] = 0; x.p[ox (i, oxKL)] = x.p[ox (i, oxKH)] = 0; x.p[op (i, oLoop)] = 0; x.p[op (i, oDet)] = 0; x.p[op (i, oDec)] = 0; x.p[op (i, oSlp)] = 0; }
        std::copy (x.p, x.p + NP, x.sm); Voice& v = x.vo[0]; float* cb[OPS]; for (int i = 0; i < OPS; ++i) cb[i] = v.o[i].comb; v = Voice(); for (int i = 0; i < OPS; ++i) { v.o[i].comb = cb[i]; if (cb[i]) std::fill (cb[i], cb[i] + x.combLen, 0.f); }
        const float note = 69 + 12 * std::log2 (130.f / 440); x.rng.s = 99; x.begin (v, 60, 1, 0); v.pitch = note; v.note = 60; x.prevNote = note;
        x.previewNote = note;
        for (int b = 0; b < 80; ++b) { x.vBlock (v, 2, b >= 64 ? &out[0][0] + (b - 64) * CB : nullptr); if (b >= 64) for (int i = 0; i < CB; ++i) mix[(b - 64) * CB + i] = .5f * (x.pvL[i * 2] + x.pvR[i * 2]); }
        v.active = false;
    }

private:
    struct K { int n; float v; int ch = 0; };
    static constexpr int HB = 63;
    float sr = 48000, sm[NP]; Voice vo[MAXV]; std::vector<float> comb; int combLen = 0; uint32_t ageC = 0; Rng rng, drng;
    // only voices up to "top" were ever used; a delay line is lent to an operator while its voice needs one
    int top = 0; struct Span { Voice* a; Voice* b; Voice* begin() const { return a; } Voice* end() const { return b; } }; Span used() { return { vo, vo + top }; }
    std::vector<float*> combFree; void giveBack (Voice& v) { for (auto& o : v.o) if (o.comb) { combFree.push_back (o.comb); o.comb = nullptr; } }
    float uniK = -1, uniG = 1; static float uniGain (float u) { return u <= 1 ? 1.f : 1 / (std::pow (std::min (u, 8.f), .25f) * std::pow (std::max (u / 8, 1.f), .4f)); }
    float busL[CB * 4], busR[CB * 4], pvL[CB * 4] {}, pvR[CB * 4] {}, hb[HB]; float dz[2][2][HB * 2] {}; int dw[2] {}; double outL[CB] {}, outR[CB] {}, warmL[CB] {}, warmR[CB] {}; int fpos = CB; double dcx[2] {}, dcy[2] {};
    pawphet::Fx fxr; pawphet::Params fp; struct Heal { double l[2] {}, d[2] {}; bool hit = false; void run (double* L, double* R, int n, float sr) { double* q[2] = { L, R }; const double k = std::exp (-1 / (.004 * sr)); for (int c = 0; c < 2; ++c) { if (hit) d[c] = l[c] - q[c][0]; if (d[c] != 0) { for (int i = 0; i < n; ++i) { q[c][i] += d[c]; d[c] *= k; } if (std::fabs (d[c]) < 1e-7) d[c] = 0; } l[c] = q[c][n - 1]; } hit = false; } } heal[2];   // joins the sound before and after a scene switch
    bool wasRun = false; float lastS[2] {}, dcl[2] {}; int slArm = -1; float accNow = 0; double bpm = 128, pos = 0; bool hostPlay = false; long lastStep = -1000000; int arpI = 0, rndStep = 0, pend = -1; double pendAt = 0;
    std::vector<K> down, latched, keys; bool pedal = false; float mw = 0, at = 0, bnd = 0, bndS = 0, mwS = 0, atS = 0, prevNote = 60, previewNote = -1; int monoNote = -1; std::vector<K> monoStack;
    float lexPart = 0, glph[3] {}, glrnd[3] {}, glnew[3] {}, laneV[LANES] {}; struct Off { int n; double t; } offQ[128]; int offs = 0; float xm[4] {}, mbSeen[xLimPush - xMbX1] {}, mbA = -1, mbM = -1, mbK = -1, mbO = 99; bool mbInit = false; multipaw::MbcP mbq;

    float secK[NP], secV[NP]; float sec (int i, float x) { if (secK[i] != x) { secK[i] = x; secV[i] = envSec (x); } return secV[i]; }   // times are worked out once, not per voice
    static double bes (double x) { double s = 1, t = 1; for (int k = 1; k < 25; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }
    bool running() const { return p[P_ARP] > .5f || p[P_SEQ] > .5f; }
    bool latchOn() const { return p[P_LATCH] > .5f; }
    std::vector<K>& keyset() { return latchOn() ? latched : down; }

    void release (Voice& v) { v.held = false; for (auto& e : v.oe) e.off(); for (auto& e : v.ge) e.off(); }
    void begin (Voice& v, int n, float vel, float u)
    {
        const int ph = (int) p[P_PHASE]; const bool was = v.active; v.active = true; v.held = true; v.sus = false; v.note = n; v.vel = vel; v.uPos = u; v.rnd = rng.bi(); v.age = ++ageC; v.fade = v.fadeT = 1; v.lage = 0; v.acc = accNow; v.sl = false; v.ch = chNow; if (! was) { v.mb = cb[v.ch] * mpeRange(); v.mp = cp[v.ch]; v.ms = cs[v.ch]; }
        if (! was) { v.fresh = true; v.hw = -1; std::memset (v.hs, 0, sizeof v.hs); v.amp = 0; std::memset (v.z, 0, sizeof v.z); v.vg[0] = v.vg[1] = v.vg[2] = 0; for (auto& e : v.oe) e = Env(); for (auto& e : v.ge) e = Env();
            for (int i = 0; i < OPS; ++i) { auto& o = v.o[i]; float* c = o.comb; const uint32_t old = o.ph; o = OpState(); o.comb = c; if ((int) p[op (i, oMode)] == 5 || (int) p[op (i, oMode)] == 10) { if (c) std::fill (c, c + combLen, 0.f); } o.ph = ph == 0 ? 0 : ph == 1 ? (uint32_t) (rng.uni() * 4294967000.f) : old; } if (ph == 0 && u != 0) for (auto& o : v.o) o.ph = (uint32_t) (rng.uni() * 4294967000.f); }
        for (int l = 0; l < 3; ++l) { v.lph[l] = 0; v.ldone[l] = false; v.lrnd[l] = rng.bi(); v.lnew[l] = rng.bi(); }
        v.dk = -1; for (float& x : v.dr) x = drng.bi();
        for (auto& e : v.oe) e.on(); for (auto& e : v.ge) e.on();
    }
    Voice* grab (int cap)
    {
        int cnt = 0; Voice* freeV = nullptr; Voice* oldR = nullptr; Voice* oldH = nullptr;
        for (auto& v : used()) { if (! v.active) { if (! freeV) freeV = &v; continue; } if (v.fadeT < 1) continue; ++cnt; if (! v.held) { if (! oldR || v.age < oldR->age) oldR = &v; } else if (! oldH || v.age < oldH->age) oldH = &v; }
        if (cnt >= cap) { Voice* k = oldR ? oldR : oldH; if (k) k->fadeT = 0; }   // stolen voices fade out on their own slot
        if (! freeV && top < MAXV) freeV = &vo[top++];
        if (! freeV) { Voice* q = &vo[0]; for (auto& v : used()) if (v.fade < q->fade) q = &v; q->active = false; freeV = q; }
        return freeV;
    }
    void playNote (int n, float vel)
    {
        const int uni = std::max (1, (int) p[P_UNI]), mode = (int) p[P_VMODE]; static const int caps[7] = { 8, 16, 32, 64, 128, 256, 512 }; const int cap = std::max (uni, caps[std::min (6, std::max (0, (int) p[P_POLY]))]);
        if (mode > 0)
        {
            bool overlap = false; for (auto& v : used()) overlap |= v.active && v.held && v.fadeT == 1;
            for (size_t i = 0; i < monoStack.size(); ++i) if (monoStack[i].n == n) { monoStack.erase (monoStack.begin() + (long) i); break; }
            if (monoStack.size() < 64) monoStack.push_back ({ n, vel, chNow });
            if (overlap) { for (auto& v : used()) if (v.active && v.fadeT == 1) { if (mode == 2) { v.note = n; v.ch = chNow; } else { const float up = v.uPos; const float pt = v.pitch; begin (v, n, vel, up); v.pitch = pt; } if (p[P_GLIDE] <= 0) v.pitch = (float) n; } prevNote = (float) n; return; }
            for (auto& v : used()) if (v.active) v.fadeT = 0;
        }
        else for (auto& v : used()) if (v.active && v.note == n && v.fadeT == 1) { if (v.held || v.sus) { v.sus = false; release (v); } }
        bool any = false; for (auto& v : used()) any |= v.active && v.held && v.fadeT == 1;
        const bool gl = p[P_GLIDE] > 0 && (p[P_GLEG] < .5f || any);
        for (int u = 0; u < uni; ++u) { Voice* v = grab (cap); begin (*v, n, vel, uni == 1 ? 0.f : 2.f * u / (uni - 1) - 1); v->pitch = gl ? prevNote : (float) n; }
        prevNote = (float) n;
    }
    void stopNote (int n)
    {
        if ((int) p[P_VMODE] > 0)
        {
            const bool top = ! monoStack.empty() && monoStack.back().n == n;
            for (size_t i = 0; i < monoStack.size(); ++i) if (monoStack[i].n == n) { monoStack.erase (monoStack.begin() + (long) i); break; }
            if (top && ! monoStack.empty()) { const K k = monoStack.back(); for (auto& v : used()) if (v.active && v.held && v.fadeT == 1) { if ((int) p[P_VMODE] == 1) { const float up = v.uPos, pt = v.pitch; begin (v, k.n, k.v, up); v.pitch = pt; } v.note = k.n; v.ch = k.ch; if (p[P_GLIDE] <= 0) v.pitch = (float) k.n; } prevNote = (float) k.n; return; }
            if (! monoStack.empty()) return;
        }
        else monoStack.clear();
        for (auto& v : used()) if (v.active && v.held && v.note == n && (! chNow || v.ch == chNow)) { if (pedal) v.sus = true; else release (v); }
    }

    Riff mel[MELS][MELN] {}; int melN[MELS] {}; struct DOn { int n; double off; }; DOn demoOn[24]; int demoN = 0, demoK = 0; double demoPos = 0;
    void demoTick()
    {
        const int want = p[P_PLAY] > .5f ? (int) p[P_MEL] + 1 : 0; if (want != demoK) demo (want); live.demoAt = -1;
        const Riff* R = nullptr; int nR = 0; if (demoK > MEL0 && demoK <= MEL0 + MELS) { R = mel[demoK - 1 - MEL0]; nR = melN[demoK - 1 - MEL0]; } else if (demoK > 0 && demoK <= (int) riffs().size()) { const auto& q = riffs()[(size_t) demoK - 1].n; R = q.data(); nR = (int) q.size(); } if (demoK < 1) return;
        if (hostPlay && std::fabs (demoPos - pos) > .06) { for (int i = 0; i < demoN; ++i) noteOff (demoOn[i].n); demoN = 0; demoPos = pos; }   // with the song
        for (int i = 0; i < demoN;) if (demoPos >= demoOn[i].off || demoOn[i].off - demoPos > 17) { noteOff (demoOn[i].n); demoOn[i] = demoOn[--demoN]; } else ++i;
        const double adv = bpm / 60 * CB / sr; double at = std::fmod (demoPos, 16.0); if (at < 0) at += 16; live.demoAt = (float) at; for (int i = 0; i < nR; ++i) { const Riff& r = R[i]; if ((r.at >= at - 1e-9 && r.at < at + adv - 1e-9) || r.at < at + adv - 16 - 1e-9) if (demoN < 24) { noteOn (r.n, r.v); demoOn[demoN++] = { r.n, demoPos + r.len }; } }
        demoPos += adv;
    }
    void clock()
    {
        const double len = divBeats()[(int) p[P_ARATE]], adv = bpm / 60 * CB / sr;
        for (int i = 0; i < offs;) if (pos >= offQ[i].t || offQ[i].t - pos > 40) { stopNote (offQ[i].n); offQ[i] = offQ[--offs]; } else ++i;
        long k = (long) std::floor (pos / len); if (k & 1) { if (pos < k * len + p[P_SWING] * len * .5) --k; }
        const int sl = std::max (1, (int) p[P_SLEN]); int s = (int) (((k % sl) + sl) % sl);
        switch ((int) p[P_SMODE]) { case 1: s = sl - 1 - s; break; case 2: { const int per = std::max (1, 2 * sl - 2), q = (int) (((k % per) + per) % per); s = q < sl ? q : per - q; break; } case 3: s = s & 1 ? sl - 1 - s / 2 : s / 2; break; case 4: if (k != lastStep) rndStep = (int) (rng.uni() * sl) % sl; s = rndStep; break; default: break; }
        auto& ks = keyset(); const bool run = running();
        if (run) live.step = s; else live.step = -1;
        for (int l = 0; l < LANES; ++l) { const float t = run ? p[lane (l, s)] : p[lane (l, 0)]; const float sec = .002f + (float) (p[P_LSMOOTH + l] * len * 60 / bpm); laneV[l] += (t - laneV[l]) * (1 - std::exp (-CB / (sr * sec))); live.lanes[l] = laneV[l]; }
        if (! run && offs == 0 && ! latched.empty() && ! latchOn()) latched.clear();
        if (run && k != lastStep) { lastStep = k; pend = s; pendAt = pos + (p[P_SEQ] > .5f ? p[stepStart (s)] * len : 0); }
        if (! run || pendAt - pos > len) pend = -1;
        if (pend >= 0 && pos >= pendAt)
        {
            const int s = pend; pend = -1;
            if (! ks.empty() && offs < 90)
            {
                const bool sq = p[P_SEQ] > .5f; float g = p[P_AGATE], ve = 1; int sh[1 + MORE] = { 0 }, ns = 1; bool on = true;
                const int armed = slArm; slArm = -1; accNow = sq && p[P_SACC + s] > .5f ? p[P_ACC] : 0.f; const bool sld = sq && p[P_SSLD + s] > .5f; if (sq) { on = p[step (s, 0)] > .5f; ns = 0; for (int z = 0; z <= MORE; ++z) { const int x = (int) std::lround (p[stepNote (s, z)]); if (x > NOFF) sh[ns++] = x; } ve = p[step (s, 2)]; g *= p[step (s, 3)]; }
                if (on)
                {
                    const int nx = (s + 1) % sl; const double off = pos + len * (sld ? (p[step (nx, 0)] > .5f ? std::max (1.55f, g) : 1.f) : g); int played[32], np = 0; const bool single = ns == 1 && (ks.size() == 1 || p[P_ARP] > .5f);
                    auto tie = [&] (int n, float v) { if (armed < 0 || ! single) return false; n = std::min (127, std::max (0, n)); int at = -1; for (int i = 0; i < offs; ++i) if (offQ[i].n == armed) at = i; if (at < 0) return false; bool any = false; for (auto& q : used()) if (q.active && q.held && q.fadeT == 1 && q.note == armed) { q.note = n; q.sl = true; q.acc = accNow; any = true; } if (! any) return false; for (auto& q : monoStack) if (q.n == armed) q.n = n; offQ[at] = { n, off }; prevNote = (float) n; (void) v; return true; }; auto one = [&] (int n, float v) { if (np == 0 && tie (n, v)) { if (sld) slArm = std::min (127, std::max (0, n)); return; } n = std::min (127, std::max (0, n)); if (sld && single) slArm = n; for (int i = 0; i < np; ++i) if (played[i] == n) return; if (np >= 24) return; played[np++] = n; for (int i = 0; i < offs; ++i) if (offQ[i].n == n) { stopNote (n); offQ[i] = offQ[--offs]; break; } playNote (n, clampf (v * ve, .02f, 1)); offQ[offs++] = { n, off }; }; auto hit = [&] (int n, float v) { for (int z = 0; z < ns; ++z) one (n + sh[z], v); };
                    if (p[P_ARP] > .5f)
                    {
                        K srt[32]; int c = 0; for (auto& q : ks) if (c < 32) srt[c++] = q; const int md = (int) p[P_AMODE], oc = std::max (1, (int) p[P_AOCT]);
                        if (md != 3) std::sort (srt, srt + c, [] (const K& a, const K& b) { return a.n < b.n; });
                        const int tot = c * oc; int i = arpI;
                        if (md == 1) i = tot - 1 - i % tot; else if (md == 2) { const int per = std::max (1, 2 * tot - 2); i %= per; if (i >= tot) i = per - i; } else if (md == 4) i = (int) (rng.uni() * tot) % tot; else if (md == 5) { i %= tot; i = i & 1 ? tot - 1 - i / 2 : i / 2; } else i %= tot;
                        ++arpI; hit (srt[i % c].n + 12 * (i / c), srt[i % c].v);
                    }
                    else { K cp[32]; int c = 0; for (auto& q : ks) if (c < 32) cp[c++] = q; for (int i = 0; i < c; ++i) hit (cp[i].n, cp[i].v); }
                }
                accNow = 0;
            }
        }
        pos += adv;
    }

    static float lfoShape (int sh, float x, float r0, float r1)
    {
        switch (sh) { case 0: return std::sin (TAU * x); case 1: return 1 - 4 * std::fabs (x - .5f); case 2: return 2 * x - 1; case 3: return 1 - 2 * x; case 4: { const float e = .01f; return x < e ? -1 + 2 * x / e : x < .5f ? 1.f : x < .5f + e ? 1 - 2 * (x - .5f) / e : -1.f; } case 5: return r0; case 6: { const float t = x * x * (3 - 2 * x); return r0 + (r1 - r0) * t; } default: return x < .01f ? x * 100 : std::exp (-6 * (x - .01f)); }
    }
    float lfoInc (int l, float mod) const { const float dt = CB / sr; if (p[lfo (l, lSync)] > .5f) return (float) (bpm / 60 / divBeats()[(int) p[lfo (l, lDiv)]]) * dt * exp2f_ (mod * 3); return lfoHz (p[lfo (l, lRate)]) * exp2f_ (mod * 5) * dt; }

    void block()
    {
        // knobs glide (8 ms), switches jump
        const float ks = 1 - std::exp (-CB / (.008f * sr)); const auto& T = table();
        for (int i = 0; i < NP; ++i) { const float d = p[i] - sm[i]; if (d != 0) sm[i] = T[(size_t) i].integer || std::fabs (d) < 1e-5f ? p[i] : sm[i] + d * ks; }
        bndS += (bnd - bndS) * ks; mwS += (mw - mwS) * ks; atS += (at - atS) * ks;
        demoTick(); clock(); wasRun = running(); if (hostPlay) fxr.beat = pos;
        for (int l = 0; l < 3; ++l) { glph[l] += lfoInc (l, 0); if (glph[l] >= 1) { glph[l] -= std::floor (glph[l]); glrnd[l] = glnew[l]; glnew[l] = rng.bi(); } }
        const int os = p[P_QUAL] > .5f ? 4 : 2, m = CB * os; std::memset (busL, 0, sizeof (float) * (size_t) m); std::memset (busR, 0, sizeof (float) * (size_t) m);
        int cnt = 0; Voice* newest = nullptr;
        for (auto& v : used()) if (v.active) { vBlock (v, os, nullptr); for (int i = 0; i < m; ++i) { busL[i] += pvL[i]; busR[i] += pvR[i]; } if (v.active) ++cnt; if (! newest || v.age > newest->age) newest = &v; }
        for (auto& v : used()) if (! v.active) giveBack (v); while (top > 0 && ! vo[top - 1].active) --top;
        lastS[0] = busL[m - 1]; lastS[1] = busR[m - 1]; if (dcl[0] != 0 || dcl[1] != 0) { const float k = std::exp (-1.f / (.0025f * sr * os)); for (int i = 0; i < m; ++i) { busL[i] += dcl[0]; busR[i] += dcl[1]; dcl[0] *= k; dcl[1] *= k; } if (std::fabs (dcl[0]) + std::fabs (dcl[1]) < 1e-6f) dcl[0] = dcl[1] = 0; lastS[0] += dcl[0]; lastS[1] += dcl[1]; }
        live.voices = cnt; if (newest) { for (int i = 0; i < OPS; ++i) live.lev[i] = newest->lv[i]; for (int i = 0; i < 3; ++i) { live.eg[i] = newest->ge[i].v; live.lfo[i] = newest->lval[i]; } live.hz = 440 * exp2f_ ((newest->pitch - 69) / 12); } else for (auto& x : live.lev) x = 0;
        if (os == 4) { half (0, busL, busR, m); half (1, busL, busR, m / 2); } else half (1, busL, busR, m);
        const double vol = sm[P_VOL] * sm[P_VOL] * 1.1 * std::pow (10.0, sm[P_TRIM] / 20.0), R = 1 - 6.2832 * 8 / sr;
        for (int i = 0; i < CB; ++i) for (int c = 0; c < 2; ++c) { const double x = (c ? busR : busL)[i]; dcy[c] = x - dcx[c] + R * dcy[c]; dcx[c] = x; (c ? outR : outL)[i] = dcy[c] * vol; }
        heal[0].run (outL, outR, CB, sr);
        // FX rack
        float fbuf[FXN]; std::copy (sm + P_FX, sm + P_FX + FXN, fbuf); for (int k = 0; k < 9; ++k) { const float t = p[P_XON + k] > .5f ? 1.f : 0.f; xg[k] += (t - xg[k]) * ks; if (std::fabs (t - xg[k]) < 1e-4f) xg[k] = t; }
        { static const int mixes[9] = { xDrvMix, -1, xOpMix, xChoMix, xMMxB, xDlyMix, xRevMix, xOtt, xDmMix }; for (int k = 0; k < 9; ++k) if (mixes[k] >= 0) fbuf[mixes[k]] *= xg[k]; if (xg[0] == 0) fbuf[xDrive] = fbuf[xTrans] = fbuf[xFuzz] = 0; fxr.eqGate = p[P_XON + onEq] > .5f ? 1 : 0; }   // the lights on the FX tabs
        const float* f = fbuf; auto md = [&] (int k, float b) { static const int own[4] = { onDrive, onMotA, onDelay, onReverb }; return (double) clampf (b + xm[k] * xg[own[k]], 0, 1); };
        fp.drive = md (0, f[xDrive]); fp.trans = f[xTrans]; fp.fuzz = f[xFuzz]; fp.drvMix = f[xDrvMix]; fp.choRate = f[xChoRate]; fp.choDepth = f[xChoDepth]; fp.choMix = md (1, f[xChoMix]);
        fp.dlyType = f[xDlyType]; fp.dlyDiv = f[xDlyDiv]; fp.dlyFb = f[xDlyFb]; fp.dlyTone = f[xDlyTone]; fp.dlyWide = f[xDlyWide]; fp.dlyMod = f[xDlyMod]; fp.dlyDuck = f[xDlyDuck]; fp.dlyShim = f[xDlyShim]; fp.dlyShift = f[xDlyShift]; fp.dlyMix = md (2, f[xDlyMix]); fp.dlyHp = cutHz (sm[P_DHP]); fp.dlyLp = cutHz (sm[P_DLP]); fp.dlySl = p[P_DSL]; fp.revSl = p[P_RSL];
        fp.revType = f[xRevType]; fp.revSize = f[xRevSize]; fp.revDecay = f[xRevDecay]; fp.revDamp = cutHz (f[xRevDamp]); fp.revPre = f[xRevPre]; fp.revMod = f[xRevMod]; fp.revShim = f[xRevShim] * sm[P_SHW]; fp.revHp = cutHz (f[xRevHp]); fp.revLp = cutHz (f[xRevLp]); 
        // two wet knobs, one shared dry sound: the dry part makes room until both together reach 100%, above that they simply add up
        const float lx = sm[P_LXW] * xg[onReverb] + f[xRevMix] * f[xLexMix], wt = f[xRevMix] * (1 - f[xLexMix]) + lx, wm = clampf (wt + xm[3] * xg[onReverb], 0, std::max (1.f, wt)); if (wt > 1e-6f) lexPart = lx / wt; fp.revMix = std::min (1.f, wm);
        fp.opPr = f[xOpPr]; fp.opGn = f[xOpGn]; fp.opMix = f[xOpMix]; fp.ottAmt = f[xOtt]; fp.dmAmt = f[xDmAmt]; fp.dmMix = f[xDmMix];
        fp.dlySync = f[xDlySync]; fp.dlyMs = f[xDlyMs]; fp.dlyRst = f[xDlyClr]; fp.revColor = f[xRevColor]; fp.revLevel = f[xRevLevel] * std::max (1.f, wm); fp.revShift = f[xRevSt]; fp.revShim2 = f[xRevShim2] * sm[P_SHW]; fp.revShift2 = f[xRevSt2]; fxr.special = f[xRevSpec];
        fp.lexMix = lexPart; fp.lexMode = f[xLexMode]; fp.lexBass = f[xLexBass]; fp.lexXover = cutHz (f[xLexX]); fp.lexShape = f[xLexShape]; fp.lexSpread = f[xLexSpread]; fp.lexDiff = f[xLexDiff]; fp.lexSpin = f[xLexSpin]; fp.lexWander = f[xLexWander]; fp.lexEarly = f[xLexEarly]; fp.opMode = f[xOpMode]; fp.dmMix = 0;
#define EQM(n) { double* t[10] = { &fp.e##n##on, &fp.e##n##ty, &fp.e##n##f, &fp.e##n##g, &fp.e##n##q, &fp.e##n##dy, &fp.e##n##th, &fp.e##n##dg, &fp.e##n##sa, &fp.e##n##am }; const float* q = sm + eqp (n - 1, 0); for (int k = 0; k < 10; ++k) *t[k] = k == qF ? cutHz (q[k]) : q[k]; }
        EQM (1) EQM (2) EQM (3) EQM (4) EQM (5) EQM (6) EQM (7) EQM (8)
#undef EQM
        for (int k = 0; k < 2; ++k)
        {
            wm::fx::ModParams q; const float rt = f[k ? xMRtB : xChoRate], wd = f[k ? xMWdB : xMWdA], fbk = f[k ? xMFbB : xMFbA]; const int no = (int) f[k ? xMNoB : xMNoA]; q.type = (int) f[k ? xMTyB : xMTyA] - 1; q.speed = .05f * std::pow (160.f, rt); q.depth = f[k ? xMDpB : xChoDepth]; q.voices = no; q.stages = no < 3 ? 0 : no < 6 ? 1 : 2; q.regen = fbk * .9f; q.phase = wd; q.spread = wd; q.shift = 4 + 46 * q.depth; q.doppler = q.depth;
            if (k && q.type < 0) { q.type = 0; q.voices = 4; q.preDelayMs = 4; }   // slot B's Ensemble: a four voice chorus
            if (q.type == 1) q.preDelayMs = .4f; fxr.setMod (k, q, k ? (double) f[xMMxB] : md (1, f[xChoMix]));
        }
        {   // MultiPaw: set up again only when one of its knobs has moved
            const int n0 = xMbX1, n1 = xLimPush; bool ch = ! mbInit; for (int k = n0; k < n1; ++k) ch |= mbSeen[k - n0] != f[k]; ch |= mbA != f[xDmAmt] || mbM != f[xDmMix] || mbK != sm[P_DMK] || mbO != sm[P_DMO]; fxr.pawWant = f[xDmMix] > .001f; ch |= mbq.on && ! fxr.pawWant && fxr.pawW <= 0;
            if (ch)
            {
                mbInit = true; for (int k = n0; k < n1; ++k) mbSeen[k - n0] = f[k]; mbA = f[xDmAmt]; mbM = f[xDmMix]; mbK = sm[P_DMK]; mbO = sm[P_DMO]; multipaw::MbcP& q = mbq; q.linearPhase = false; q.sysLA = 1.5f; q.limOn = false; q.autoGain = false; q.slope = 2; q.outG = mbO; q.on = mbM > .001f || fxr.pawW > 0; q.mix = mbM * 100; for (int k = 0; k < 3; ++k) q.x[k] = cutHz (f[xMbX1 + k]);
                static const float at_[4] = { .5f, 40, 15.2f, 10.7f }, re[4] = { 30, 120, 90, 39 };
                for (int b = 0; b < 4; ++b) { auto& z = q.b[b]; const float* w = f + xMb + b * 4; z.thr = pawThr (w[0], mbA); z.u = w[1]; z.atk = at_[b] * f[xMbAtk]; z.rel = re[b] * f[xMbRel]; if ((b == 1 || b == 2) && std::fabs (f[xMbRel] - 1) < .02f) z.rel = .5f;   // Release at 1: the two middle bands choose their own, as in the real one
                    z.knee = z.u < .6f; z.boost = std::min (36.f, -z.thr * z.u * mbK); z.outG = w[2]; z.lOut = w[3]; z.lOn = z.u > .001f || w[3] < -.01f; }
                fxr.mpaw.setMBC (q);
            }
        }
        fxr.push = std::pow (10.0, f[xLimPush] / 20.0); fxr.ceilLin = std::pow (10.0, f[xLimCeil] / 20.0);
        fxr.run (outL, outR, CB, fp, bpm); heal[1].run (outL, outR, CB, sr); live.opGR = (float) fxr.opGR; live.limGR = (float) fxr.limGR; for (int b = 0; b < 4; ++b) { live.dmGR[b] = mbM > .001f ? fxr.mpaw.bandGr[b] : 0; live.mbLv[b] = fxr.mpaw.bandLvl[b]; live.mbLim[b] = mbM > .001f ? fxr.mpaw.bandLimGr[b] : 0; } for (int b = 0; b < EQB; ++b) live.eqd[b] = (float) fxr.eqDyn[b];
        safe.run (outL, outR, CB, std::pow (10.0, sm[P_MOUT] / 20.0) * (sm[P_MOUT] <= -59.9f ? 0 : 1), p[P_SAFE] > .5f); live.safeGR = (float) safe.gr;
        for (int i = 0; i < CB; ++i) { live.eqA[live.ew] = fxr.eqTapIn[i]; live.eqB[live.ew] = fxr.eqTapOut[i]; live.ew = (live.ew + 1) & 4095; }
        for (int i = 0; i < CB; ++i) if (! std::isfinite (outL[i]) || ! std::isfinite (outR[i])) { outL[i] = outR[i] = 0; bad = true; }
        if (bad) { bad = false; mbInit = false; fxr.reset (sr); for (auto& v : used()) v.active = false; dcx[0] = dcx[1] = dcy[0] = dcy[1] = 0; std::memset (dz, 0, sizeof dz); }
    }
    bool bad = false;
    void half (int st, float* L, float* R, int n)
    {
        for (int i = 0; i < n; i += 2)
        {
            for (int k = 0; k < 2; ++k) { const int w = dw[st]; dz[st][0][w] = dz[st][0][w + HB] = L[i + k]; dz[st][1][w] = dz[st][1][w + HB] = R[i + k]; dw[st] = w + 1 == HB ? 0 : w + 1; }
            const float* a = dz[st][0] + dw[st]; const float* b = dz[st][1] + dw[st]; float x = 0, y = 0; for (int k = 0; k < HB; ++k) { x += a[k] * hb[k]; y += b[k] * hb[k]; } L[i / 2] = x; R[i / 2] = y;
        }
    }

public:
    float tuning (int n) const   // semitones away from equal tuning
    {
        const int sc = (int) p[P_SCALE]; if (sc == 0 || previewNote > 0) return 0; const int k = ((n - (int) p[P_SROOT]) % 12 + 12) % 12; if (sc == 7) return p[P_SCT + k] / 100;
        static const float t[6][12] = { { 0, 11.73f, 3.91f, 15.64f, -13.69f, -1.96f, -9.78f, 1.96f, 13.69f, -15.64f, 17.6f, -11.73f }, { 0, -9.78f, 3.91f, -5.87f, 7.82f, -1.96f, 11.73f, 1.96f, -7.82f, 5.87f, -3.91f, 9.78f }, { 0, -23.95f, -6.84f, 10.26f, -13.69f, 3.42f, -20.53f, -3.42f, -27.37f, -10.26f, 6.84f, -17.11f },
            { 0, -9.78f, -7.82f, -5.87f, -9.78f, -1.96f, -11.73f, -3.91f, -7.82f, -11.73f, -3.91f, -7.82f }, { 0, -9.78f, -6.84f, -5.87f, -13.69f, -1.96f, -9.78f, -3.42f, -7.82f, -10.26f, -3.91f, -11.73f }, { 0, 0, 0, 0, -50, 0, 0, 0, 0, 0, 0, -50 } };
        return t[sc - 1][k] / 100;
    }
private:
    float r_hz (int j, const float* d, float base) const { const float* q = sm + op (j, 0); const float* r = p + op (j, 0); const float dp = d[dOpP + j], b2 = dp * std::fabs (dp); return clampf (r[oFixed] > .5f ? fixHz (q[oHz]) * exp2f_ (b2 * 3) : 440 * exp2f_ ((base - 69 + b2 * 36 + q[oDet] / 100) / 12) * ratioOf (r[oCoarse], q[oFine]), .01f, sr * .47f); }
    float yb[OPS][CB * 4];
    // One operator over n samples. in: what is patched into it, y: result. fb: how much of itself it hears.
    void opRun (OpCtl& k, OpState& o, const float* in, bool any, float* y, int n, float fb, float dfb, const Tables& tb)
    {
        float w[CB * 4]; uint32_t ph[CB * 4]; const uint32_t inc = k.inc; const bool selfy = fb > 0 || dfb != 0;
        auto look = [&] (uint32_t f) -> float
        {
            if (k.bend > 0) { float x = (float) f * 2.3283064e-10f; const float b = .5f - k.bend; x = x < b ? x * k.slopeA : .5f + (x - b) * k.slopeB; f = (uint32_t) (int64_t) (clampf (x, 0, .9999999f) * 4294967296.f); }
            if (k.wave == 0) { const uint32_t i = f >> 20; const float t = (float) (int) (f & 0xfffff) * 9.5367432e-7f; return tb.sine[i] + (tb.sine[i + 1] - tb.sine[i]) * t; }
            const uint32_t i = f >> 21; const float t = (float) (int) (f & 0x1fffff) * 4.7683716e-7f, a = k.t0[i] + (k.t0[i + 1] - k.t0[i]) * t, b = k.t1[i] + (k.t1[i + 1] - k.t1[i]) * t; return a + (b - a) * k.mipF;
        };
        const bool table_ = k.wave < NW; float a0 = k.a0; const float da = k.da;
        if (selfy && n > 1)   // hears itself: has to go one by one
        {
            if (k.mode == 0 && table_)
            {
                float y0 = o.y, y1 = o.y1, lp = o.lp; uint32_t p0 = o.ph; for (int i = 0; i < n; ++i) { float pm = (fb + dfb * i) * (y0 + y1); if (any) { lp += (in[i] - lp) * k.lpk; pm += lp * k.gr; } p0 += inc; const float s = look (p0 + (uint32_t) (int64_t) (pm * 4294967296.f)) * (a0 + da * i); y1 = y0; y0 = s; y[i] = s; } o.ph = p0; o.lp = lp; k.a0 = a0 + da * n;
            }
            else for (int i = 0; i < n; ++i) { opRun (k, o, in + i, any, y + i, 1, fb + dfb * i, 0, tb); o.y1 = o.y; o.y = y[i]; }
            return;
        }
        const uint32_t p0 = o.ph; for (int i = 0; i < n; ++i) ph[i] = p0 + inc * (uint32_t) (i + 1); o.ph = p0 + inc * (uint32_t) n;
        if (selfy) ph[0] += (uint32_t) (int64_t) (fb * (o.y + o.y1) * 4294967296.f);
        if (k.mode == 0 && any) { float lp = o.lp; if (k.lpk >= 1) { for (int i = 0; i < n; ++i) ph[i] += (uint32_t) (int64_t) (in[i] * k.gr * 4294967296.f); lp = in[n - 1]; } else for (int i = 0; i < n; ++i) { lp += (in[i] - lp) * k.lpk; ph[i] += (uint32_t) (int64_t) (lp * k.gr * 4294967296.f); } o.lp = lp; }
        if (table_) for (int i = 0; i < n; ++i) w[i] = look (ph[i]);
        else if (k.wave == W_NOISE) for (int i = 0; i < n; ++i) { o.nz += (rng.bi() * 1.2f - o.nz) * .65f; w[i] = o.nz; }
        else if (k.wave == W_PINK) for (int i = 0; i < n; ++i) { const float x = rng.bi() * .5f; o.s1p = .99765f * o.s1p + x * .0990460f * 1.6f; o.s2p = .96300f * o.s2p + x * .2965164f * 1.6f; o.s3p = .57000f * o.s3p + x * 1.0526913f * 1.6f; w[i] = o.s1p + o.s2p + o.s3p + x * .1848f; }
        else for (int i = 0; i < n; ++i) { const uint32_t e8 = ph[i] >> 28; if (e8 != o.lastPh) { o.lastPh = e8; o.hold2 = rng.bi(); } o.nz += (o.hold2 - o.nz) * .4f; w[i] = o.nz; }
        switch (k.mode)
        {
            case 1: { const float gr = k.gr, dry = k.dry; for (int i = 0; i < n; ++i) { const float x = in[i] * 1.6f; w[i] = w[i] * (1 - gr) + w[i] * (x * (1 - dry) + std::fabs (x) * dry) * gr * 1.3f; } break; }
            case 2: for (int i = 0; i < n; ++i) { const float x = w[i] * k.mx + in[i], hp = (x - (k.k + k.g) * o.s1 - o.s2) / (1 + k.g * (k.g + k.k)), b = k.g * hp + o.s1; o.s1 = clampf (b + k.g * hp, -8, 8); const float l = k.g * b + o.s2; o.s2 = clampf (l + k.g * b, -8, 8); w[i] = k.ty == 0 ? l : k.ty == 1 ? hp : k.ty == 2 ? b * k.k : hp + l; } break;
            case 3: for (int i = 0; i < n; ++i) { const float gg = clampf (k.gr * exp2f_ (clampf (in[i] * 4, -6, 6)), .0005f, 1.3f), t = gg * (1 + gg * gg * .333f), hp = (w[i] - (k.k + t) * o.s1 - o.s2) / (1 + t * (t + k.k)), b = t * hp + o.s1; o.s1 = clampf (b + t * hp, -8, 8); const float l = t * b + o.s2; o.s2 = clampf (l + t * b, -8, 8); w[i] = k.ty == 0 ? l : k.ty == 1 ? hp : k.ty == 2 ? b * k.k : hp + l; } break;
            case 4: fold (k, o, in, w, n, tb); break;
            case 5: if (! o.comb) break; for (int i = 0; i < n; ++i) { float rp = o.w - k.len; while (rp < 0) rp += combLen; const int i0 = (int) rp & (combLen - 1); const float f = rp - (int) rp; const float x = o.comb[i0] + (o.comb[(i0 + 1) & (combLen - 1)] - o.comb[i0]) * f; o.lp += (x - o.lp) * k.k; o.comb[o.w] = ftanh ((w[i] * .12f * k.mx + in[i] * 1.6f + o.lp * k.g) * .5f) * 2; o.w = (o.w + 1) & (combLen - 1); w[i] = x * 1.2f; } break;
            case 6: if (k.ty == 1) { for (int i = 0; i < n; ++i) { o.hp += k.gr; if (o.hp >= 1) { o.hp -= std::floor (o.hp); o.s1 = clampf (o.s1 + (w[i] * k.mx + in[i] > o.s1 ? k.bias : -k.bias), -1, 1); } w[i] = o.s1; } break; }   // one bit: every tick goes one fixed step up or down, as the sample channel of an 8-bit console does
                for (int i = 0; i < n; ++i) { o.hp += k.gr; if (o.hp >= 1) { o.hp -= std::floor (o.hp); o.s1 = std::round ((w[i] * k.mx + in[i]) * k.bias) / k.bias; } w[i] = o.s1; } break;
            case 7: { float lp = o.lp; for (int i = 0; i < n; ++i) { const float x = w[i] * k.mx + in[i]; lp += (x - lp) * k.lpk; const float u = (x + lp * k.g) * k.gr; w[i] = (k.ty == 1 ? clampf (u * 1.1f - .1f * u * u * u * .333f, -1, 1) * .95f + .05f * ftanh (u) : k.ty == 2 ? ftanh (u + .35f) - .336f : k.ty == 3 ? ftanh (ftanh (u * 2) * 1.6f + .3f * ftanh (u)) : ftanh (u)) * k.bias; } o.lp = lp; break; }
            case 8: for (int i = 0; i < n; ++i) { const float x = w[i] * k.mx + in[i]; float u0 = x + o.s1 * k.k; const float h = k.g; float* z[4] = { &o.lp, &o.s2, &o.hold, &o.hp }; for (int t = 0; t < 4; ++t) { const float u = *z[t] - h * u0; *z[t] = u0 + h * u; u0 = u; } o.s1 = clampf (u0, -4, 4); w[i] = (x + u0) * .6f; } break;
            case 9: for (int i = 0; i < n; ++i) { const float x = w[i] * k.mx + in[i], hp = (x - (k.k + k.g) * o.s1 - o.s2) / (1 + k.g * (k.g + k.k)), b = k.g * hp + o.s1; o.s1 = clampf (b + k.g * hp, -8, 8); const float l = k.g * b + o.s2; o.s2 = clampf (l + k.g * b, -8, 8); w[i] = k.ty == 1 ? x + l * k.gr : k.ty == 2 ? x + hp * k.gr : x + b * k.k * k.gr; } break;
            case 10: if (! o.comb) break; for (int i = 0; i < n; ++i) { float rp = o.w - k.len; while (rp < 0) rp += combLen; const int i0 = (int) rp & (combLen - 1); const float f = rp - (int) rp, x = o.comb[i0] + (o.comb[(i0 + 1) & (combLen - 1)] - o.comb[i0]) * f, d = w[i] * k.mx + in[i]; o.comb[o.w] = ftanh ((d + x * k.g) * .5f) * 2; o.w = (o.w + 1) & (combLen - 1); w[i] = (d + x) * .75f; } break;
            case 11: { float lp = o.lp; for (int i = 0; i < n; ++i) { const float x = clampf ((w[i] * k.mx + in[i]) * k.gr, -4, 4); float v; if (k.ty == 1) { const float t = ftanh (x); v = t * (1.5f - .5f * t * t) - .35f * std::sin (3 * x); } else if (k.ty == 2) { const float t = ftanh (x); v = 4 * t * t * t - 3 * t; } else if (k.ty == 3) { const float t = ftanh (x); v = 2 * t * std::fabs (t) - t + .5f * (t * t - .3f); } else v = std::sin (1.5707963f * x); lp += (v - lp) * k.lpk; w[i] = lp; } o.lp = lp; break; }
            default: break;
        }
        for (int i = 0; i < n; ++i) y[i] = w[i] * (a0 + da * i);
        k.a0 = a0 + da * n;
    }
    // Sine folder at 4 times the internal rate. Each step uses the exact average of the folded curve between two points
    // (antiderivative method), then a short low-pass brings it back down.
    static void fold (OpCtl& k, OpState& o, const float* in, float* w, int n, const Tables& tb)
    {
        auto sn = [&] (float c) { const float y = (c - std::floor (c)) * 4096; const int i0 = std::min (4095, (int) y); return tb.sine[i0] + (tb.sine[i0 + 1] - tb.sine[i0]) * (y - i0); };
        const float a = k.gr * .25f, b = k.bias * .5f; auto& f = o.fd;
        for (int i = 0; i < n; ++i)
        {
            f.x3 = f.x2; f.x2 = f.x1; f.x1 = f.x0; f.x0 = (w[i] * k.mx + in[i]) * a + b; float s = 0;
            const float c1 = .5f * (f.x1 - f.x3), c2 = f.x3 - 2.5f * f.x2 + 2 * f.x1 - .5f * f.x0, c3 = .5f * (f.x0 - f.x3) + 1.5f * (f.x2 - f.x1);
            for (int u = 1; u <= 4; ++u) { const float t = u * .25f, x = f.x2 + t * (c1 + t * (c2 + t * c3)), dx = x - f.px; const float y = std::fabs (dx) < .02f ? sn (.5f * (x + f.px)) : (sn (f.px + .25f) - sn (x + .25f)) / (TAU * dx); f.px = x; for (int q = 11; q > 0; --q) f.h[q] = f.h[q - 1]; f.h[0] = y; }
            static const float H[6] = { .0043f, .0207f, .0561f, .1040f, .1457f, .1692f }; for (int q = 0; q < 6; ++q) s += H[q] * (f.h[q] + f.h[11 - q]); w[i] = s;
        }
    }
    void vBlock (Voice& v, int os, float* pv)
    {
        const float dt = CB / sr, osr = sr * os; const int N = CB * os; const auto& tb = tables();
        // --- sources ---
        float s[NSRC] {}; const float ts = exp2f_ (-(v.note - 60) / 48.f);   // higher notes run slightly faster envelopes
        for (int e = 0; e < 3; ++e) { const float* g = p + eg (e, 0); s[sEF + e] = v.ge[e].run (dt, 0, sec (eg (e, eA), g[eA]), sec (eg (e, eD), g[eD]) * ts * (e == 0 ? 1 - .5f * v.acc : 1), g[eLoop] > .5f ? 0.f : g[eS], g[eLoop] > .5f ? .0005f : .0005f, g[eLoop] > .5f ? 0.f : g[eS], sec (eg (e, eR), g[eR]) * ts, 4, g[eLoop] > .5f); }
        v.lage += dt; const float lr[3] = { modS[&v - vo][0], modS[&v - vo][1], modS[&v - vo][2] };
        for (int l = 0; l < 3; ++l)
        {
            const int md = (int) p[lfo (l, lMode)], sh = (int) p[lfo (l, lShape)]; float x;
            if (md == 0 && lr[l] == 0) x = lfoShape (sh, glph[l], glrnd[l], glnew[l]);
            else { if (! v.ldone[l]) { v.lph[l] += lfoInc (l, lr[l]); if (v.lph[l] >= 1) { if (md == 2) { v.lph[l] = .99999f; v.ldone[l] = true; } else { v.lph[l] -= std::floor (v.lph[l]); v.lrnd[l] = v.lnew[l]; v.lnew[l] = rng.bi(); } } } x = lfoShape (sh, v.lph[l], v.lrnd[l], v.lnew[l]); if (v.ldone[l] && sh != 5 && sh != 6 && sh != 2 && sh != 3) x = sh == 1 ? -1.f : x; }
            const float fd = p[lfo (l, lFade)]; if (fd > 0) x *= std::min (1.f, v.lage / envSec (fd)); v.lval[l] += (x - v.lval[l]) * std::min (1.f, dt / .0012f); s[sL1 + l] = v.lval[l];
        }
        s[sVel] = v.vel; s[sKey] = (v.note - 60) / 48.f; s[sMW] = mwS; if (v.held || v.sus) { const float a = 1 - std::exp (-dt / .005f); v.mb += ((v.ch ? cb[v.ch] * mpeRange() : 0) - v.mb) * a; v.mp += (cp[v.ch] - v.mp) * a; v.ms += (cs[v.ch] - v.ms) * a; } s[sAT] = std::max (atS, v.mp); s[sSlide] = v.ms; s[sBend] = bndS; s[sRnd] = v.rnd; for (int l = 0; l < 4; ++l) { s[sLane + l] = laneV[l]; s[sMacro + l] = sm[P_MACRO + l]; }
        float d[NDST] {};
        for (int m = 0; m < SLOTS; ++m) { const int a = (int) p[mat (m, 0)], to = (int) p[mat (m, 2)]; if (! a || ! to) continue; const int via = (int) p[mat (m, 1)]; float x = s[a] * sm[mat (m, 3)]; if (via) x *= s[via]; d[to] += x; }
        for (int l = 0; l < 3; ++l) modS[&v - vo][l] = d[dL1 + l];
        if (v.age == ageC) for (int k = 0; k < 4; ++k) xm[k] += (d[dXDrv + k] - xm[k]) * .2f;
        // --- pitch ---
        const float target = previewNote > 0 ? previewNote : (float) v.note; if (p[P_GLIDE] > 0 && previewNote < 0) { const float c = 1 - std::exp (-dt / (envSec (p[P_GLIDE]) * .3f)); v.pitch += (target - v.pitch) * c; } else if (v.sl && previewNote < 0) { v.pitch += (target - v.pitch) * (1 - std::exp (-dt / .02f)); } else v.pitch = target;
        v.driftT += (rng.bi() - v.driftT) * dt * 3; v.driftV += (v.driftT - v.driftV) * dt * 4;
        const float cub = d[dPitch] * std::fabs (d[dPitch]) * 24;
        const float vib = s[sL1] * (sm[P_L1P] * sm[P_L1P] * 12 + mwS * .35f);
        const float ud = clampf (sm[P_UDET] + d[dUni], 0, 1);
        const float base = v.pitch + tuning (v.note) + p[P_TRANS] + 12 * p[P_OCT] + sm[P_TUNE] / 100 + bndS * p[P_BEND] + v.mb + vib + cub + s[sEP] * sm[P_PENV] + v.uPos * ud * ud * .9f + (v.driftV * 6 + v.rnd * .12f) * sm[P_DRIFT];
        // drift: besides the tuning, every note gets its own small offsets: envelope times, operator levels, tuning and shape, cutoff and level
        const float dk_ = sm[P_DRIFT], dk2 = dk_ * dk_; v.dcT += (drng.bi() - v.dcT) * dt * 3; v.dcV += (v.dcT - v.dcV) * dt * 4;
        if (std::fabs (dk_ - v.dk) > 1e-4f) { v.dk = dk_; for (int i = 0; i < OPS; ++i) { v.dE[i] = exp2f_ (dk_ * .3f * v.dr[i]); v.dP[i] = exp2f_ (dk2 * .005f * v.dr[12 + i]); } }
        // --- operators ---
        OpCtl c[OPS]; const float fmA = clampf (sm[P_FMAMT] + d[dFM] * 1.5f, 0, 3); const float fbAdd = d[dFb]; bool need[OPS] {}; bool anyPan = false, alive = false; int carr = 0;
        for (int i = 0; i < OPS; ++i) { need[i] = p[op (i, oOn)] > .5f && sm[op (i, oOut)] > .0005f; if (need[i]) { ++carr; anyPan |= std::fabs (sm[op (i, oPan)]) > .002f; } }
        for (int k = 0; k < OPS; ++k) for (int i = 0; i < OPS; ++i) if (! need[i] && p[op (i, oOn)] > .5f) for (int j = 0; j < OPS; ++j) if (i != j && need[j] && sm[route (i, j)] > .0005f) need[i] = true;
        float maxMod[OPS] {}; const float gd = (p[P_GDEC] + d[dDec]) * .5f;
        for (int i = 0; i < OPS; ++i)
        {
            const float* q = sm + op (i, 0); const float* r = p + op (i, 0); const float* xq = sm + ox (i, 0); const bool dec = p[ox (i, oxEG)] > .5f; const float ts = v.note == 60 ? 1.f : exp2f_ (-(v.note - 60) / 12.f * xq[oxRK]);
            const float e = v.oe[i].run (dt * v.dE[i], sec (op (i, oDly), r[oDly]), sec (op (i, oAtt), clampf (r[oAtt] + p[P_GATK] * .8f, 0, 1)), sec (op (i, oDec), clampf (r[oDec] + gd, 0, 1)) * ts, r[oBrk], sec (op (i, oSlp), clampf (r[oSlp] + gd, 0, 1)) * ts, r[oLoop] > .5f ? 0.f : r[oSus], sec (op (i, oRel), clampf (r[oRel] + gd, 0, 1)) * ts, r[oCrv] * 8, r[oLoop] > .5f, dec);
            if (p[op (i, oOn)] > .5f && sm[op (i, oOut)] > .0005f && ! v.oe[i].idle()) alive = true;
            const float lev = clampf (q[oLevel] + d[dOpL + i], 0, 1); float a = lev * lev * e * (dec ? (q[oVel] > 0 ? exp2f_ (13.9f * q[oVel] * (std::pow (std::max (v.vel, .008f), .3f) - 1)) : 1.f) : 1 - q[oVel] * (1 - v.vel)); { const float dk = (v.note - p[ox (i, oxKN)]) / 12.f, sl = dk < 0 ? xq[oxKL] : xq[oxKH]; if (sl != 0 && dk != 0) a *= clampf (exp2f_ (std::fabs (dk) * sl * 4), 0, 4); } if (q[oKey] != 0) a *= clampf (exp2f_ (q[oKey] * (v.note - 60) / 12.f), 0, 2);
            if (dk_ > 0) a *= 1 + dk_ * .16f * v.dr[6 + i];
            if (p[op (i, oOn)] < .5f) a = 0;
            if (a < 1e-5f) a = 0;
            v.lv[i] = a; auto& o = v.o[i]; auto& k = c[i]; k.use = need[i] && (a > 0 || (o.a > 0 && ! v.fresh) || (int) r[oMode] == 5 || (int) r[oMode] == 10); if (v.fresh) o.a = 0; k.a0 = o.a; k.da = (a - o.a) / N; o.a = a;
        }
        for (int j = 0; j < OPS; ++j)
        {
            auto& k = c[j]; auto& o = v.o[j]; k.nIn = 0; if (! k.use) { o.y = o.y1 = 0; if (need[j]) o.ph += (uint32_t) ((double) (r_hz (j, d, base)) / osr * 4294967296.0) * (uint32_t) N;   // a silent operator keeps its place in the wave
                for (int i = 0; i < OPS; ++i) v.rs[i * 6 + j] = sm[route (i, j)] * (i == j ? 1.f : fmA); continue; }
            const float* q = sm + op (j, 0); const float* r = p + op (j, 0); k.mode = (int) r[oMode]; if ((k.mode == 5 || k.mode == 10) && ! o.comb && ! combFree.empty()) { o.comb = combFree.back(); combFree.pop_back(); std::fill (o.comb, o.comb + combLen, 0.f); } k.wave = waveSlot ((int) r[oWave]); k.ty = (int) p[ox (j, oxTy)];
            for (int i = 0; i < OPS; ++i)
            {
                float t = sm[route (i, j)]; if (i == j) { t = clampf (t + (t > 0 ? fbAdd : 0), 0, 1); t = t * (p[P_FBR] > .5f ? 1.05f : .42f); } else t *= fmA; float& old = v.rs[i * 6 + j]; if (v.fresh) old = t;
                if ((t > .0004f || old > .0004f) && (i == j || c[i].use)) { k.src[k.nIn] = i; k.r0[k.nIn] = old; k.dr[k.nIn] = (t - old) / N; ++k.nIn; maxMod[j] += std::max (t, old) * std::max (v.lv[i], c[i].a0); } old = t;
            }
            const float hz = r_hz (j, d, base) * (r[oFixed] < .5f ? v.dP[j] : 1.f);
            k.inc = (uint32_t) ((double) hz / osr * 4294967296.0); k.bend = clampf (q[oBend] + d[dOpB + j] + std::max (0.f, dk_ - .3f) * .06f * (1 + v.dr[12 + j]), 0, 1) * .48f; const float w = .5f - k.bend; k.slopeA = .5f / w; k.slopeB = .5f / (1 - w);
            const float tA = clampf (q[oA] + d[dOpT + j], 0, 1), tB = q[oB]; k.mA = tA; k.mB = tB; k.oG = .5f;
            float spread = hz / osr * k.slopeA; if (k.mode == 0) spread *= 1 + 3 * maxMod[j] * tA * 2; if (k.mode == 4) spread *= 1 + (1 + tA * tA * 14) * .35f; const float mip = clampf (std::log2 (std::max (spread * 1024 * 1.15f, 1.f)), 0, MIPS - 1.001f); const int mi = (int) mip; k.mipF = mip - mi; if (k.wave < NW) { k.t0 = tb.w (k.wave, mi); k.t1 = tb.w (k.wave, mi + 1); }
            if (k.mode == 11) { k.t0 = tb.w (k.wave < NW ? k.wave : 0, std::min (MIPS - 2, mi + 1)); k.t1 = tb.w (k.wave < NW ? k.wave : 0, std::min (MIPS - 1, mi + 2)); }
            k.mx = q[oMix]; k.lpk = 1; k.g = k.k = k.len = k.bias = k.gr = 0; k.dry = 1;
            switch (k.mode)
            {
                case 0: k.gr = 4 * tA; k.lpk = 1 - std::exp (-TAU * 200 * std::pow (100.f, 1 - tB) * 4 / osr); if (tB < .001f) k.lpk = 1; break;
                case 1: k.gr = tA; k.dry = tB; break;
                case 2: case 3: { const float f = clampf (hz * exp2f_ (tA * 8 - 2), 20, osr * .4f); k.g = std::tan (3.14159265f * std::min (f / osr, .45f)); k.k = 2 * (1 - .97f * tB); k.gr = f / osr * 3.14159265f; break; }
                case 4: k.gr = 1 + tA * tA * 14; k.bias = (tB - .3f) * 1.4f; if (tB < .3f) k.bias = 0; break;
                case 5: { k.len = clampf (osr / std::max (hz, 23.f) - 1.f, 2, (float) combLen - 4); k.g = std::pow (.001f, 1 / (std::max (hz, 23.f) * envSec (.35f + tA * .6f))); k.k = 1 - std::exp (-TAU * clampf (hz * 2 * std::pow (60.f, tB), 200, 18000) / osr); k.len -= (1 - k.k) / std::max (k.k, .05f) * .8f; k.len = std::max (2.f, k.len); break; }
                case 6: if (k.ty == 1) { k.gr = clampf (hz * exp2f_ (9 - tA * 6) / osr, 0, 1); k.bias = .0315f * exp2f_ (tB * 3); break; } k.gr = clampf (hz * exp2f_ (6 - tA * 6) / osr, 0, 1); k.bias = exp2f_ (1 + (1 - tB) * 9); break;
                case 7: k.gr = 1 + tA * tA * 40; k.bias = 1 / std::pow (k.gr, .25f); k.g = tB * 3; k.lpk = 1 - std::exp (-TAU * 180 / osr); break;
                case 8: { const float w0 = std::tan (3.14159265f * clampf (hz * exp2f_ (tA * 6), 30, osr * .4f) / osr); k.g = (1 - w0) / (1 + w0); k.k = tB * .85f; break; }
                case 9: { const float f = clampf (hz * exp2f_ (tA * 8 - 2), 20, osr * .4f), db = (tB - .5f) * 36; k.g = std::tan (3.14159265f * std::min (f / osr, .45f)); const float A = std::pow (10.f, db / 20); k.k = k.ty == 0 ? (db < 0 ? 1.4f / std::max (A, .1f) : 1.4f) : 1.41f; k.gr = A - 1; break; }
                case 10: k.len = clampf ((.0005f + .0395f * tA * tA) * osr, 2, (float) combLen - 4); k.g = tB * .93f; break;
                case 11: k.gr = .5f + tA * tA * 6; k.lpk = 1 - std::exp (-TAU * clampf (18000 * std::pow (.05f, tB), 500, osr * .4f) / osr); break;
                default: break;
            }
            const float out = q[oOut] * (p[op (j, oOn)] > .5f ? 1 : 0), pn = q[oPan]; k.oL = out * (anyPan ? std::sqrt (.5f * (1 - pn)) * 1.41421356f : 1.f); k.oR = out * (anyPan ? std::sqrt (.5f * (1 + pn)) * 1.41421356f : 1.f);
        }
        // --- filter ---
        const bool fon = p[P_FON] > .5f; const int ft = (int) p[P_FTYPE]; const float cn = clampf (sm[P_FCUT] + v.acc * .09f + s[sEF] * sm[P_FENV] + s[sL2] * sm[P_L2C] * .5f + d[dCut] + (v.vel - 1) * sm[P_FVEL] * .5f + sm[P_FKEY] * (v.pitch - 60) / 12 * .1003f + dk_ * (.035f * v.dr[19] + 1.2f * v.dcV), 0, 1.05f);
        if (v.age == ageC) live.cut = cn; const float res = clampf (sm[P_FRES] + d[dRes] + v.acc * .12f * (sm[P_FRES] > .3f), 0, 1), g1 = std::tan (3.14159265f * std::min (cutHz (cn) / osr, .42f)); if (v.fresh) { v.fg = g1; v.fk = res; } float g = v.fg, rs = v.fk; const float dg = (g1 - g) / N, dr = (res - rs) / N; v.fg = g1; v.fk = res;
        float vg[3] {}, dv_[3] {}, va[3] {}; if (fon && ft == 10)   // three formants, the cutoff walks through the vowels
        {
            float fr[3]; vowelAt (cn, fr, va); for (int q = 0; q < 3; ++q) { const float gg = std::tan (3.14159265f * std::min (fr[q] / osr, .42f)); if (v.vg[q] == 0) v.vg[q] = gg; vg[q] = v.vg[q]; dv_[q] = (gg - vg[q]) / N; v.vg[q] = gg; }
        }
        const float drv = 1 + sm[P_FDRV] * sm[P_FDRV] * 12, mk = 1 / std::pow (drv, .6f); const bool dOn = drv > 1.001f;
        // --- voice level ---
        v.fade += clampf (v.fadeT - v.fade, -dt / .006f, dt / .006f); if (p[P_UNI] != uniK) { uniK = p[P_UNI]; uniG = uniGain (uniK); }
        v.accS += (v.acc - v.accS) * std::min (1.f, dt / .004f); const float amp = (1 + .55f * v.accS) * v.fade * (1 - sm[P_VEL] * (1 - v.vel) * .9f) * clampf (1 + d[dVol], 0, 2) * .62f * uniG * (1 + dk_ * .1f * v.dr[18]); const float pan = clampf (v.uPos * sm[P_USPR] + d[dPan], -1, 1), tl = std::sqrt (.5f * (1 - pan)) * 1.41421356f * amp, tr = std::sqrt (.5f * (1 + pan)) * 1.41421356f * amp;
        if (v.fresh) { v.pL = tl; v.pR = tr; } float aL = v.pL, aR = v.pR; const float dL = (tl - aL) / N, dR = (tr - aR) / N; v.pL = tl; v.pR = tr; v.fresh = false;
        const int chs = anyPan ? 2 : 1; int ord[OPS], no = 0; for (int j = OPS - 1; j >= 0; --j) if (c[j].use) ord[no++] = j;

        // Order the operators so that every one runs after the ones that feed it. Then each can work on a whole block at once.
        // With a loop in the patch that is impossible, so those patches go sample by sample.
        bool done[OPS] {}; int topo[OPS], nt = 0; for (int pass = 0; pass < OPS && nt < no; ++pass) for (int q = 0; q < no; ++q) { const int j = ord[q]; if (done[j]) continue; bool ok = true; for (int e = 0; e < c[j].nIn; ++e) ok = ok && (c[j].src[e] == j || done[c[j].src[e]]); if (ok) { done[j] = true; topo[nt++] = j; } }
        const bool loop = nt < no; const int* run = loop ? ord : topo; const int chunk = loop ? 1 : N; float mL[CB * 4], mR[CB * 4], ib[CB * 4]; std::memset (mL, 0, sizeof mL); std::memset (mR, 0, sizeof mR);
        for (int n0 = 0; n0 < N; n0 += chunk) for (int q = 0; q < no; ++q)
        {
            const int j = run[q]; auto& k = c[j]; auto& o = v.o[j]; float fb = 0, dfb = 0; bool any = false; float* y = yb[j] + n0;
            for (int e = 0; e < k.nIn; ++e) { const int i = k.src[e]; const float r = k.r0[e], dr = k.dr[e]; if (i == j) { fb = r * .5f; dfb = dr * .5f; k.r0[e] = r + dr * chunk; continue; }
                if (loop) { ib[0] = (any ? ib[0] : 0.f) + r * v.o[i].y; } else { const float* yi = yb[i]; if (any) for (int n = 0; n < N; ++n) ib[n] += (r + dr * n) * yi[n]; else for (int n = 0; n < N; ++n) ib[n] = (r + dr * n) * yi[n]; } any = true; k.r0[e] = r + dr * chunk; }
            if (! any) for (int n = 0; n < chunk; ++n) ib[n] = 0;
            opRun (k, o, ib, any, y, chunk, fb, dfb, tb); o.y1 = chunk > 1 ? y[chunk - 2] : o.y; o.y = y[chunk - 1];
            const float oL = k.oL, oR = k.oR; if (oL + oR > 0) { for (int n = 0; n < chunk; ++n) mL[n0 + n] += y[n] * oL; if (chs == 2) for (int n = 0; n < chunk; ++n) mR[n0 + n] += y[n] * oR; }
        }
        if (pv) for (int j = 0; j < OPS; ++j) for (int n = 0; n < N; n += os) pv[j * 256 + n / os] = c[j].use ? yb[j][n] : 0;
        // Two operators a few cents apart, one bending the other, also make a slow wander far below the note. Nobody hears it, but it eats
        // level and pushes drive and compressors around. A gentle low cut that follows the note, more than two octaves under it, takes it out.
        // Plain oscillators and fixed frequencies (kicks) make none, so they pass untouched.
        {
            bool fm = false, fix = false; for (int j = 0; j < OPS; ++j) if (c[j].use) { fm |= c[j].nIn > 0 || c[j].mode != 0 || c[j].bend > .001f || d[dOpB + j] != 0; fix |= p[op (j, oFixed)] > .5f && c[j].oL + c[j].oR > 0; } const float to = fm && ! fix ? 1.f : 0.f; if (v.hw < 0) v.hw = to; const float w0 = v.hw; v.hw += clampf (to - v.hw, -dt / .02f, dt / .02f);
            if (w0 > 0 || v.hw > 0)
            {
                const float hg = std::tan (3.14159265f * clampf (88 * exp2f_ ((base - 69) / 12), 4, 400) / osr), hk = 1.41421356f, hd = 1 / (1 + hg * (hg + hk)), dw = (v.hw - w0) / N;
                for (int h = 0; h < chs; ++h) { float* x = h ? mR : mL; float a = v.hs[h][0], b = v.hs[h][1], w = w0; for (int n = 0; n < N; ++n) { const float hp = (x[n] - (hk + hg) * a - b) * hd, bp = hg * hp + a, lo = hg * bp + b; a = hg * hp + bp; b = hg * bp + lo; w += dw; x[n] += (hp - x[n]) * w; } v.hs[h][0] = a; v.hs[h][1] = b; }
            }
            else std::memset (v.hs, 0, sizeof v.hs);
        }
        for (int n = 0; n < N; ++n)
        {
            float sL = mL[n], sR = mR[n];
            if (fon)
            {
                g += dg; rs += dr; float* xx[2] = { &sL, &sR };
                for (int h = 0; h < chs; ++h)
                {
                    float x = *xx[h]; float* z = v.z[h]; if (dOn) x = ftanh (x * drv) * mk;
                    if (ft == 2) { const float G = g / (1 + g), kk = rs * 4.1f, G2 = G * G, S = (G * G2 * z[0] + G2 * z[1] + G * z[2] + z[3]) / (1 + g); float u = ftanh ((x * (1 + kk * .45f) - kk * S) / (1 + kk * G2 * G2)); for (int t = 0; t < 4; ++t) { const float vv = (u - z[t]) * G, y = vv + z[t]; z[t] = y + vv; u = y; } x = u; }
                    else if (ft == 9) { const float G = g / (1 + g), kk = rs * 8.2f, G2 = G * G, S = (G2 * z[0] + G * z[1] + z[2]) / (1 + g); float u = (ftanh (x * (1 + kk * .3f)) - kk * S) / (1 + kk * G2 * G); u = 1.4f * ftanh (u * .7143f); for (int t = 0; t < 3; ++t) { const float vv = (u - z[t]) * G, y = vv + z[t]; z[t] = y + vv; u = y; } x = u * 1.15f; }
                    else if (ft == 10) { const float kq = .26f - .19f * rs; float sum = x * .3f; for (int q = 0; q < 3; ++q) { const float gv = vg[q] + dv_[q] * n, hp = (x - (kq + gv) * z[q * 2] - z[q * 2 + 1]) / (1 + gv * (gv + kq)), b = gv * hp + z[q * 2], l = gv * b + z[q * 2 + 1]; z[q * 2] = gv * hp + b; z[q * 2 + 1] = gv * b + l; sum += b * kq * va[q] * (1.6f + rs * 1.4f); } x = sum; }
                    else if (ft == 3) { const float kk = 2 - rs * 2.12f; const float bs = ftanh (z[0] * 1.4f) * .714f; const float hp = (x * 1.5f - kk * bs - g * bs - z[1]) / (1 + g * (g + std::max (kk, .05f))); const float b = g * hp + z[0], l = g * b + z[1]; z[0] = clampf (g * hp + b, -4, 4); z[1] = clampf (g * b + l, -4, 4); x = ftanh (l * 1.2f); }
                    else
                    {
                        const bool two = ft == 1 || ft == 6; const float kk = 2 * (1 - rs * .985f), k0 = two ? 1.85f : kk;
                        auto svf = [&] (float in, float* q, float kq, int m) { const float hp = (in - (kq + g) * q[0] - q[1]) / (1 + g * (g + kq)), b = g * hp + q[0], l = g * b + q[1]; q[0] = g * hp + b; q[1] = g * b + l; q[0] = clampf (q[0], -12, 12); q[1] = clampf (q[1], -12, 12); return m == 0 ? l : m == 1 ? b * kq : m == 2 ? hp : m == 3 ? hp + l : in + b * (2 - kq) * 1.5f; };
                        const int m = ft <= 1 ? 0 : ft == 4 ? 1 : ft == 5 || ft == 6 ? 2 : ft == 7 ? 3 : 4; x = svf (x, z, k0, m); if (two) x = svf (x, z + 2, kk * .75f + .01f, m);
                    }
                    *xx[h] = x;
                }
            }
            if (chs == 1) sR = sL; pvL[n] = sL * aL; pvR[n] = sR * aR; aL += dL; aR += dR;
        }
        if ((! alive && ! v.held) || v.fade <= 0) v.active = false;
        if (! alive && v.held && carr == 0) v.active = v.held;
        for (int j = 0; j < OPS; ++j) if (! std::isfinite (v.o[j].y) || ! std::isfinite (v.z[0][0])) { v.active = false; for (int n = 0; n < N; ++n) pvL[n] = pvR[n] = 0; break; }
    }
    float modS[MAXV][3] {}; float xg[9] { 1, 1, 1, 1, 1, 1, 1, 1, 1 };

    // Master Out and the clean limiter behind it. Peaks between the samples are estimated too. Below the ceiling the signal is left alone, bit for bit.
    struct Safe
    {
        static constexpr int TP = 12; int la = 72; double sr = 48000, on = 1, g = 1, gr = 0; std::vector<double> dl, dr, need, mn; std::vector<int> q; int w = 0, qh = 0, qn = 0; double sum = 72; long t = 0; std::vector<long> qt; double h[2][TP] {}; float fir[3][TP]; int fw = 0;
        void reset (double s)
        {
            sr = s; la = std::max (16, (int) std::lround (.0015 * s)); dl.assign ((size_t) la + 8, 0); dr = dl; need.assign ((size_t) la, 1); mn.assign ((size_t) la, 1); qt.assign ((size_t) la + 2, 0); qh = qn = 0; w = 0; t = 0; sum = la; g = 1; gr = 0; std::memset (h, 0, sizeof h); fw = 0;
            for (int p = 0; p < 3; ++p) { double S = 0; const double fr = (p + 1) / 4.0; for (int k = 0; k < TP; ++k) { const double x = k - (TP / 2 - 1) - fr, a = 3.14159265358979 * x, y = std::fabs (x) < 1e-9 ? 1 : std::sin (a) / a, win = .5 + .5 * std::cos (3.14159265358979 * x / (TP / 2 + .5)); fir[p][k] = (float) (y * win); S += y * win; } for (auto& c : fir[p]) c = (float) (c / S); }
        }
        void run (double* L, double* R, int n, double gain, bool use)
        {
            const double kOn = 1 - std::exp (-1 / (.01 * sr)), rel = 1 - std::exp (-1 / (.12 * sr)); constexpr double C = .977, TC = 1.0; const int D = la + 6, N = la + 8;
            for (int i = 0; i < n; ++i)
            {
                const double l = L[i] * gain, r = R[i] * gain; double pk = std::max (std::fabs (l), std::fabs (r)); if (! std::isfinite (pk)) { L[i] = R[i] = 0; continue; }
                for (int c = 0; c < 2; ++c) { for (int k = 0; k < TP - 1; ++k) h[c][k] = h[c][k + 1]; h[c][TP - 1] = c ? r : l; }
                double nd = std::min (1.0, C / std::max (1e-9, std::max (std::fabs (h[0][TP / 2 - 1]), std::fabs (h[1][TP / 2 - 1])))); (void) pk;
                double far = 0; for (auto& c : h) for (double x : c) far = std::max (far, std::fabs (x));
                if (far > .7) for (int p = 0; p < 3; ++p) for (int c = 0; c < 2; ++c) { double y = 0; for (int k = 0; k < TP; ++k) y += h[c][k] * fir[p][k]; nd = std::min (nd, TC / std::max (1e-9, std::fabs (y))); }
                // smallest gain needed over the look-ahead, then a moving average of it: no step ever reaches the sound
                const int s = (int) (t % la); need[(size_t) s] = nd; const int qs = (int) qt.size(); while (qn > 0 && need[(size_t) (qt[(size_t) ((qh + qn - 1) % qs)] % la)] >= nd) --qn; qt[(size_t) ((qh + qn) % qs)] = t; ++qn; while (qt[(size_t) qh] <= t - la) { qh = (qh + 1) % qs; --qn; }
                const double m = need[(size_t) (qt[(size_t) qh] % la)]; sum += m - mn[(size_t) s]; mn[(size_t) s] = m; ++t; if (s == 0) { sum = 0; for (double x : mn) sum += x; }
                double box = sum / la; if (box > .9999999) box = 1; g = box < g ? box : g + (box - g) * rel; if (box == 1 && g > .99999) g = 1;
                on += ((use ? 1.0 : 0.0) - on) * kOn; if (std::fabs ((use ? 1.0 : 0.0) - on) < 1e-5) on = use ? 1 : 0;
                dl[(size_t) w] = l; dr[(size_t) w] = r; const int rd = (w - D + N) % N; const double k = on == 1 ? g : 1 + (g - 1) * on; L[i] = dl[(size_t) rd] * k; R[i] = dr[(size_t) rd] * k; w = (w + 1) % N;
            }
            gr = -20 * std::log10 (std::max (1e-6, 1 + (g - 1) * on));
        }
    };
    Safe safe;
};
}
