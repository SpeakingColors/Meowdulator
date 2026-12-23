// Reads sounds made for other six operator synths and turns them into Meowdulator sounds.
//   .syx   banks of 32 voices and single voices in the classic DX7 layout (DX7, TX7, TX816, DX7II voice banks, Dexed cartridges, ...)
//          banks and single voices of the four operator family (TX81Z, DX11, DX21, DX27, DX100)
//   .op6program / .op6lib   program files of the opsix family
// Only the file layout is read. Nothing from any other product is included. Every byte is bounds checked and every value is clamped.
#pragma once
#include "Engine.h"
#include "Presets.h"
#include <cctype>
namespace meowd
{
struct Imported { std::string name, cat, text; };
struct ImportResult { std::vector<Imported> v; std::string msg; int approx = 0; };

inline std::string cleanName (const std::string& s) { std::string o; for (char ch : s) { const unsigned char c = (unsigned char) ch; if (c == '\t' || c == '\n') continue; const char k = c >= 32 && c < 127 ? ch : ' '; if (k == ' ' && ! o.empty() && o.back() == ' ') continue; o += k; } size_t a = o.find_first_not_of (' '), b = o.find_last_not_of (' '); return a == std::string::npos ? std::string() : o.substr (a, std::min<size_t> (b - a + 1, 28)); }
inline std::string guessCat (const std::string& name, float att, float sus)   // from the name first, then from the envelope
{
    std::string n; for (char c : name) n += (char) std::tolower ((unsigned char) c); auto h = [&] (std::initializer_list<const char*> l) { for (auto w : l) if (n.find (w) != std::string::npos) return true; return false; };
    if (h ({ "bassoon", "basson" })) return "Lead"; if (h ({ "bass", "bas ", "bs ", "sub" }) || (n.size() > 3 && n.compare (n.size() - 3, 3, "bas") == 0)) return "Bass"; if (h ({ "bell", "chime", "glock", "vib", "marim", "xylo", "celest", "gong", "tubul", "kalim", "mallet" })) return "Bells"; if (h ({ "brass", "horn", "trump", "tromb", "tuba", "sax", "brs" })) return "Brass";
    if (h ({ "drum", "kick", "snare", "hat", "tom", "perc", "conga", "timp", "cymb", "clap", "bongo", "wood" })) return "Drum"; if (h ({ "pad", "string", "strg", "choir", "voice", "vox", "ensemb", "orch", "warm", "aah", "ooh" })) return "Pad"; if (h ({ "lead", "solo", "sync", "flute", "oboe", "clar", "violin", "harmon" })) return "Lead";
    if (h ({ "piano", "pno", "e.p", "ep ", "rhod", "wurl", "clav", "harps", "organ", "org", "key", "tine", "accord" })) return "Keys"; if (h ({ "pluck", "guit", "gtr", "harp", "koto", "sitar", "banjo", "pizz", "lute" })) return "Pluck"; if (h ({ "stab", "hit" })) return "Stab"; if (h ({ "fx", "sfx", "noise", "laser", "wind", "train", "storm", "explo", "wave", "heli", "ufo" })) return "FX"; if (h ({ "arp", "seq" })) return "Sequence";
    return att > .3f ? "Pad" : sus > .5f ? "Lead" : "Keys";
}
// level match: every imported sound lands at the loudness of the factory sounds
inline void importLevel (Patch& q, const std::string& cat)
{
    static std::unique_ptr<Engine> e; if (! e) { e = std::make_unique<Engine>(); e->prepare (48000); } const float sr = 48000;
    q.p[P_TRIM] = 0; float t = 0; const int n0 = cat == "Bass" || cat == "Drum" ? 36 : 60; std::vector<float> L (480), R (480);
    for (int it = 0; it < 2; ++it)
    {
        std::copy (q.p, q.p + NP, e->p); e->p[P_TRIM] = t; e->p[P_SEQ] = e->p[P_ARP] = 0; e->p[P_POLY] = 2; e->panic(); for (int b = 0; b < 3; ++b) e->render (L.data(), R.data(), 480); e->noteOn (n0, .85f); if (n0 == 60 && cat != "Lead" && cat != "Screech" && cat != "FX") { e->noteOn (64, .85f); e->noteOn (67, .85f); } double pk = 0, best = 0, w[8] {}; int k = 0;
        const int blocks = envSec (q.p[op (0, oAtt)]) > .5f ? 220 : 110; for (int b = 0; b < blocks; ++b) { e->render (L.data(), R.data(), 480); double s = 0; for (int i = 0; i < 480; ++i) { s += .5 * (L[(size_t) i] * L[(size_t) i] + R[(size_t) i] * R[(size_t) i]); pk = std::max (pk, (double) std::max (std::fabs (L[(size_t) i]), std::fabs (R[(size_t) i]))); } w[k++ & 7] = s / 480; double a = 0; for (double x : w) a += x; best = std::max (best, a / 8); }
        if (pk < 1e-5) return; t = clampf (t + (float) std::min (20 * std::log10 (.7 / pk), std::max (-24., -18 - 10 * std::log10 (best + 1e-12))), -24, 24);
    }
    q.p[P_TRIM] = std::round (t * 10) / 10;
}

// ---------------------------------------------------------------- DX7 -----
// The level, rate, scaling and pitch tables are those published in Google's music-synthesizer-for-android (Apache License 2.0).
struct Dx
{
    static int lut (int l) { static const int t[20] = { 0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46 }; return l >= 20 ? 28 + l : t[std::max (0, l)]; }
    static float t2p (double sec) { return clampf ((float) (std::log (std::max (1e-3, sec) / 1e-3) / std::log (12000.0)), 0, 1); }   // seconds to envelope knob
    static void unpack (const uint8_t* b, uint8_t* u)   // 128 packed bytes to 155
    {
        for (int o = 0; o < 6; ++o) { const uint8_t* s = b + o * 17; uint8_t* d = u + o * 21; std::memcpy (d, s, 11); d[11] = s[11] & 3; d[12] = (s[11] >> 2) & 3; d[13] = s[12] & 7; d[20] = (s[12] >> 3) & 15; d[14] = s[13] & 3; d[15] = (s[13] >> 2) & 7; d[16] = s[14]; d[17] = s[15] & 1; d[18] = (s[15] >> 1) & 31; d[19] = s[16]; }
        std::memcpy (u + 126, b + 102, 8); u[134] = b[110] & 31; u[135] = b[111] & 7; u[136] = (b[111] >> 3) & 1; std::memcpy (u + 137, b + 112, 4); u[141] = b[116] & 1; u[142] = (b[116] >> 1) & 7; u[143] = (b[116] >> 4) & 7; std::memcpy (u + 144, b + 117, 11);
    }
    static void clean (uint8_t* u) { static const uint8_t mx[21] = { 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 3, 3, 7, 3, 7, 99, 1, 31, 99, 14 }; for (int o = 0; o < 6; ++o) for (int k = 0; k < 21; ++k) u[o * 21 + k] = std::min<uint8_t> (u[o * 21 + k] & 127, mx[k]); static const uint8_t g[19] = { 99, 99, 99, 99, 99, 99, 99, 99, 31, 7, 1, 99, 99, 99, 99, 1, 5, 7, 48 }; for (int k = 0; k < 19; ++k) u[126 + k] = std::min<uint8_t> (u[126 + k] & 127, g[k]); }
    // The envelope counts in steps of 64 samples at 44.1 kHz, 2^24 units are one doubling of the level.
    static int inc (int rate, int rs) { const int q = std::min (63, ((rate * 41) >> 6) + rs); return (4 + (q & 3)) << (8 + (q >> 2)); }
    static double fall (double fromOct, double toOct, int rate, int rs) { return std::max (0.0, fromOct - toOct) * 16777216.0 / inc (rate, rs) * 64 / 44100.0; }
    static double rise (double fromOct, double toOct, int rate, int rs)   // time to 90% of the amplitude
    {
        double l = std::max (fromOct, 1716 / 256.0) * 16777216.0; const double t = (toOct - .152) * 16777216.0; const int k = inc (rate, rs); int n = 0; while (l < t && n < 60000) { l += std::floor ((17.0 * 16777216 - l) / 16777216) * k; ++n; } return n * 64 / 44100.0;
    }
    static int levelScale (int note, const uint8_t* d) { static const uint8_t ex[33] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 27, 33, 39, 47, 56, 66, 80, 94, 110, 126, 142, 158, 174, 190, 206, 222, 238, 250 }; const int of = note - d[8] - 17; const int gr = std::abs (of) / 3, dep = of >= 0 ? d[10] : d[9], cv = of >= 0 ? d[12] : d[11]; const int s = cv == 0 || cv == 3 ? (gr * dep * 329) >> 12 : (ex[std::min (gr, 32)] * dep * 329) >> 15; return cv < 2 ? -s : s; }

    static Imported convert (uint8_t* u)
    {
        clean (u); Patch q; float* p = q.p; auto put = [&] (int i, float v) { p[i] = clampP (i, v); };
        float r[36], o6[6]; routesFrom (classicAlgos()[u[134]], r, o6); const int fb = u[135]; bool wide = fb == 7;
        for (int i = 0; i < 36; ++i) { const bool self = i % 7 == 0; float v = r[i]; if (self && v > 0) v = fb ? std::pow (2.f, (float) fb - 8) / (wide ? .525f : .21f) : 0; put (P_ROUTE + i, v); }
        if (u[134] == 3) put (route (3, 5), fb ? std::pow (2.f, (float) fb - 8) : 0); if (u[134] == 5) put (route (4, 5), fb ? std::pow (2.f, (float) fb - 8) : 0);   // the two loops that run through several operators
        put (P_FBR, wide); put (P_VEL, 0); put (P_DRIFT, 0); put (P_PHASE, u[136] ? 0 : 2);
        float att = 0, sus = 0, big = 0; int slot = 0;
        for (int i = 0; i < 6; ++i)
        {
            const uint8_t* d = u + (5 - i) * 21; const int kv = d[15]; const double tl = std::min (127, lut (d[16]) + 0) / 8.0 + ((kv * 15 + 7) >> 3) / 16.0;   // in doublings, hardest velocity
            const double full = 127 / 8.0; auto L = [&] (int k) { return std::max (.0625, (lut (d[4 + k]) >> 1) / 4.0 + tl - 4256 / 256.0); };   // absolute level of an envelope point, in doublings; 15 is full scale
            const double top = 63 / 4.0 + full - 4256 / 256.0; const int rs = (d[13] * 13) >> 3; double l[4] = { L (0), L (1), L (2), L (3) }; const double fl = 1.5;
            double tA, tD, tS; int pk = 0; double pkL = l[0];
            if (l[1] > l[0] + .01) { pk = 1; pkL = l[1]; } if (l[2] > pkL + .01) { pk = 2; pkL = l[2]; }
            tA = rise (l[3], l[0], d[0], rs); if (pk >= 1) tA += l[1] > l[0] ? rise (l[0], l[1], d[1], rs) : fall (l[0], l[1], d[1], rs); if (pk >= 2) tA += rise (l[1], l[2], d[2], rs);
            double b = pk == 0 ? l[1] : l[2], s = l[2]; const double floorL = std::max (fl, pkL - 13.3); b = std::max (b, floorL); s = std::max (s, floorL);
            if (pk == 0) { tD = fall (pkL, b, d[1], rs); tS = s > b ? rise (b, s, d[2], rs) : fall (b, s, d[2], rs); if (tD > 12) { b = pkL - (pkL - b) * 12 / tD; tD = 12; } if (tS > 12) { s = b + (s - b) * 12 / tS; tS = 12; } } else { tD = pk == 1 ? fall (pkL, s, d[2], rs) : .001; tS = .001; if (tD > 12) { s = b = pkL - (pkL - s) * 12 / tD; tD = 12; } }
            const double tR = fall (13.3, 0, d[3], rs); auto rel = [&] (double x) { return x <= floorL + .01 ? 0.f : (float) std::pow (2.0, x - pkL); };
            const float amp = (float) std::pow (2.0, std::min (0.0, pkL - top)); put (op (i, oLevel), d[16] == 0 || pkL < fl ? 0.f : std::sqrt (amp)); put (op (i, oOut), o6[i]);
            put (op (i, oAtt), t2p (tA / .83)); put (op (i, oDec), t2p (tD)); put (op (i, oBrk), rel (b)); put (op (i, oSlp), t2p (tS)); put (op (i, oSus), rel (s)); put (op (i, oRel), t2p (tR)); put (ox (i, oxEG), 1); put (ox (i, oxRK), d[13] / 8.f);
            put (op (i, oVel), kv / 7.f); put (op (i, oA), .5f); put (op (i, oB), 0); put (op (i, oDet), (d[20] - 7) * .9f);
            if (d[17]) { put (op (i, oFixed), 1); put (op (i, oHz), (float) (((d[18] & 3) + d[19] / 100.0 + 1) / 5)); } else { put (op (i, oCoarse), d[18]); put (op (i, oFine), d[19] / 100.f); }
            const int c = d[8] + 17; put (ox (i, oxKN), (float) c); const int c0 = c, c1 = std::min (127, c + 24), c2 = std::max (0, c - 24); if (c1 > c0) put (ox (i, oxKH), levelScale (c1, d) / 8.f * 12 / (c1 - c0) / 4); if (c0 > c2) put (ox (i, oxKL), levelScale (c2, d) / 8.f * 12 / (c0 - c2) / 4);
            const float a0 = amp * o6[i]; if (a0 > big) { big = a0; att = p[op (i, oAtt)]; sus = p[op (i, oSus)]; }
            static const float am[4] = { 0, .26f, .43f, 1 }; const float ad = am[d[14]] * u[140] / 99.f; if (ad > .01f && slot < 10 && p[op (i, oLevel)] > 0) { const float lv = p[op (i, oLevel)]; put (op (i, oLevel), lv * (1 - .5f * ad)); put (mat (slot, 0), sL1); put (mat (slot, 2), (float) (dOpL + i)); put (mat (slot, 3), -.5f * ad * lv); ++slot; }
        }
        // LFO
        static const int shp[6] = { 1, 3, 2, 4, 0, 5 }; int sr = u[137] == 0 ? 1 : (165 * u[137]) >> 6; sr *= sr < 160 ? 11 : 11 + ((sr - 160) >> 4); const float hz = sr * .005865f; put (lfo (0, lShape), (float) shp[u[142]]); put (lfo (0, lRate), std::log (hz / .02f) / std::log (1500.f)); put (lfo (0, lMode), u[141] ? 1.f : 0.f);
        { const int a = 99 - u[138]; if (a < 99) { const int k = (16 + (a & 15)) << (1 + (a >> 4)), k2 = std::max (0x80, k & 0xff80); const double un = 25190424.0; put (lfo (0, lFade), t2p (2147483648.0 / (un * k) + 2147483648.0 / (un * k2))); } }
        static const int ps[8] = { 0, 10, 20, 33, 55, 92, 153, 255 }; put (P_L1P, std::sqrt (((165 * u[139]) >> 6) * ps[u[143]] / 65536.f));
        // pitch envelope: one rise or start offset and one fall
        auto pt = [] (int l) { static const int8_t t[100] = { -128, -116, -104, -95, -85, -76, -68, -61, -56, -52, -49, -46, -43, -41, -39, -37, -35, -33, -32, -31, -30, -29, -28, -27, -26, -25, -24, -23, -22, -21, -20, -19, -18, -17, -16, -15, -14, -13, -12, -11, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 38, 40, 43, 46, 49, 53, 58, 65, 73, 82, 92, 103, 115, 127 }; return t[l] * 12 / 32.f; };
        auto prate = [] (int r, float semis) { static const uint8_t t[100] = { 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 16, 16, 17, 18, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 30, 31, 33, 34, 36, 37, 38, 39, 41, 42, 44, 46, 47, 49, 51, 53, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 79, 82, 85, 88, 91, 94, 98, 102, 106, 110, 115, 120, 125, 130, 135, 141, 147, 153, 159, 165, 171, 178, 185, 193, 202, 211, 232, 243, 254, 255 }; return std::fabs (semis) / 12 / (t[r] / 21.3f); };
        const float s4 = pt (u[133]), s1 = pt (u[130]), s2 = pt (u[131]), s3 = pt (u[132]);
        if (std::fabs (s4) + std::fabs (s1) + std::fabs (s2) + std::fabs (s3) > .01f)
        {
            float a = 0, d = 0, m = 0; if (std::fabs (s1) >= std::fabs (s4) && std::fabs (s1) >= std::fabs (s2)) { m = s1; a = prate (u[126], s1 - s4); d = prate (u[127], s2 - s1) + (std::fabs (s3 - s2) > .1f ? prate (u[128], s3 - s2) : 0); } else if (std::fabs (s4) >= std::fabs (s2)) { m = s4; d = prate (u[126], s1 - s4); } else { m = s2; a = prate (u[126], s1 - s4) + prate (u[127], s2 - s1); d = prate (u[128], s3 - s2); }
            put (P_PENV, m); put (eg (1, eA), t2p (a)); put (eg (1, eD), t2p (d * 1.6f)); put (eg (1, eS), std::fabs (m) > .01f ? clampf (s3 / m, 0, 1) : 0); put (eg (1, eR), t2p (prate (u[129], s3 - s4)));
        }
        put (P_TRANS, (float) u[144] - 24);
        Imported x; std::string nm; for (int k = 0; k < 10; ++k) nm += (char) (u[145 + k] & 127); x.name = cleanName (nm); if (x.name.empty()) x.name = "No name"; x.cat = guessCat (x.name, att, sus); importLevel (q, x.cat); x.text = toText (p); return x;
    }
    static bool blank (const uint8_t* u) { int z = 0; for (int i = 0; i < 6; ++i) z += u[i * 21 + 16] > 0; return z == 0 || std::memcmp (u + 145, "INIT VOICE", 10) == 0; }
};

// ------------------------------------------------------ four operators ----
// TX81Z, DX11, DX21, DX27, DX100. Speeds follow the documented envelope of the chip family (18.6 kHz steps of 0.094 dB, a doubling every four rates).
struct Fx4
{
    struct O { int ar = 31, d1 = 31, d2 = 0, rr = 15, dl = 15, ls = 0, rs = 0, am = 0, kv = 0, out = 0, crs = 4, det = 3, fix = 0, rg = 0, fin = 0, w = 0, sh = 0; };
    O o[4]; int g[25] {}; char nm[11] {};   // g: algorithm, feedback, lfo speed, delay, pitch, amp, sync, wave, pitch range, amp range, transpose, mono, bend, porta mode, porta time ...
    static int slot (int k) { static const int s[4] = { 3, 1, 2, 0 }; return s[k]; }   // files hold operators 4, 2, 3, 1
    void name (const uint8_t* d) { for (int i = 0; i < 10; ++i) nm[i] = (char) (d[i] & 127); }
    void bank (const uint8_t* d)   // 128 packed bytes
    {
        for (int k = 0; k < 4; ++k) { auto& x = o[slot (k)]; const uint8_t* b = d + k * 10; const uint8_t* e = d + 73 + k * 2; x.ar = b[0]; x.d1 = b[1]; x.d2 = b[2]; x.rr = b[3]; x.dl = b[4]; x.ls = b[5]; x.am = b[6] >> 6; x.kv = b[6]; x.out = b[7]; x.crs = b[8]; x.rs = b[9] >> 3; x.det = b[9]; x.sh = e[0] >> 4; x.fix = e[0] >> 3; x.rg = e[0]; x.w = e[1] >> 4; x.fin = e[1]; }
        g[0] = d[40]; g[1] = d[40] >> 3; g[6] = d[40] >> 6; for (int i = 0; i < 4; ++i) g[2 + i] = d[41 + i]; g[7] = d[45]; g[9] = d[45] >> 2; g[8] = d[45] >> 4; g[10] = d[46]; g[11] = d[48] >> 3; g[14] = d[49]; name (d + 57);
    }
    void single (const uint8_t* d) { for (int k = 0; k < 4; ++k) { auto& x = o[slot (k)]; const uint8_t* b = d + k * 13; x.ar = b[0]; x.d1 = b[1]; x.d2 = b[2]; x.rr = b[3]; x.dl = b[4]; x.ls = b[5]; x.rs = b[6]; x.am = b[8]; x.kv = b[9]; x.out = b[10]; x.crs = b[11]; x.det = b[12]; } for (int i = 0; i < 25; ++i) g[i] = d[52 + i]; name (d + 77); }
    void extra (const uint8_t* d) { for (int k = 0; k < 4; ++k) { auto& x = o[slot (k)]; const uint8_t* b = d + k * 5; x.fix = b[0]; x.rg = b[1]; x.fin = b[2]; x.w = b[3]; x.sh = b[4]; } }
    void clean() { for (auto& x : o) { x.ar &= 31; x.d1 &= 31; x.d2 &= 31; x.rr = std::max (1, x.rr & 15); x.dl &= 15; x.ls = std::min (99, x.ls & 127); x.rs &= 3; x.am &= 1; x.kv &= 7; x.out = std::min (99, x.out & 127); x.crs &= 63; x.det = std::min (6, x.det & 7); x.fix &= 1; x.rg &= 7; x.fin &= 15; x.w &= 7; x.sh &= 3; } static const int m[12] = { 7, 7, 127, 127, 127, 127, 1, 3, 7, 3, 63, 1 }; for (int i = 0; i < 12; ++i) g[i] &= m[i]; for (int i = 2; i < 6; ++i) g[i] = std::min (99, g[i]); g[10] = std::min (48, g[10]); }
    static double ratio (int c, int f)
    {
        static const float a[64] = { .5f, .71f, .78f, .87f, 1, 1.41f, 1.57f, 1.73f, 2, 2.82f, 3, 3.14f, 3.46f, 4, 4.24f, 4.71f, 5, 5.19f, 5.65f, 6, 6.28f, 6.92f, 7, 7.07f, 7.85f, 8, 8.48f, 8.65f, 9, 9.42f, 9.89f, 10, 10.38f, 10.99f, 11, 11.3f, 12, 12.11f, 12.56f, 12.72f, 13, 13.84f, 14, 14.1f, 14.13f, 15, 15.55f, 15.57f, 15.7f, 16.96f, 17.27f, 17.3f, 18.37f, 18.84f, 19.03f, 19.78f, 20.41f, 20.76f, 21.2f, 21.98f, 22.49f, 23.55f, 24.22f, 25.95f };
        static const float b[64] = { .93f, 1.32f, 1.37f, 1.62f, 1.93f, 2.73f, 3.04f, 3.35f, 2.93f, 4.14f, 3.93f, 4.61f, 5.08f, 4.93f, 5.55f, 6.18f, 5.93f, 6.81f, 6.96f, 6.93f, 7.75f, 8.54f, 7.93f, 8.37f, 9.32f, 8.93f, 9.78f, 10.27f, 9.93f, 10.89f, 11.19f, 10.93f, 12, 12.46f, 11.93f, 12.6f, 12.93f, 13.73f, 14.03f, 14.01f, 13.93f, 15.46f, 14.93f, 15.42f, 15.6f, 15.93f, 16.83f, 17.19f, 17.17f, 18.24f, 18.74f, 18.92f, 19.65f, 20.31f, 20.65f, 21.06f, 21.88f, 22.38f, 22.47f, 23.45f, 24.11f, 25.02f, 25.84f, 27.57f };
        return c < 4 ? a[c] + (b[c] - a[c]) / 7 * std::min (f, 7) : a[c] + (b[c] - a[c]) / 15 * f;
    }
    static double fixed (int rg, int c, int f) { return (c < 4 ? 8 + std::min (f, 7) : 16 * (c / 4) + f) * (double) (1 << rg); }
    static double steps (int r) { r = std::min (63, std::max (0, r)); return 18643.1 * (4 + (r & 3)) / 8 * std::pow (2.0, (r >> 2) - 11); }   // envelope steps in a second

    Imported convert (int& approx)
    {
        clean(); Patch q; float* p = q.p; auto put = [&] (int i, float v) { p[i] = clampP (i, v); }; float r[36], o6[6]; routesFrom (rackAlgos()[(size_t) g[0]], r, o6);
        const double fbc = g[1] ? std::pow (2.0, g[1] - 6) : 0; const bool wide = fbc > .8; for (int i = 0; i < 36; ++i) put (P_ROUTE + i, i == 21 ? (float) (fbc / 2 / (wide ? 1.05 : .42)) : i % 7 ? r[i] : 0);
        put (P_FBR, wide); put (P_VEL, 0); put (P_DRIFT, 0); put (P_PHASE, 0); float att = 0, sus = 0, big = 0; int sl_ = 0; bool odd = false;
        for (int i = 4; i < 6; ++i) { put (op (i, oOn), 0); put (op (i, oLevel), 0); put (op (i, oOut), 0); }
        for (int i = 0; i < 4; ++i)
        {
            const O& x = o[i]; const int rs = 15 >> (3 - x.rs), sh = i == 0 ? 0 : x.sh; auto dbs = [&] (int rate) { return rate ? steps (rate * 2 + rs) * .09375 / (1 << sh) : 0.0; };   // fall in dB a second
            static const uint8_t lo[20] = { 127, 122, 118, 114, 110, 107, 104, 102, 100, 98, 96, 94, 92, 90, 88, 86, 85, 84, 82, 81 }; const double tl = (x.out < 20 ? lo[x.out] : 99 - x.out) * .75; const float amp = x.out ? (float) std::pow (10.0, -tl / 20) * (x.w == 2 ? .682f : 1) : 0.f;
            const double tA = x.ar == 0 ? 12 : x.ar * 2 + rs >= 62 ? .001 : 4.63 * 16 / steps (x.ar * 2 + rs), b0 = (x.dl == 0 ? 93 : (15 - x.dl) * 3) / (double) (1 << sh), end = 80; double b = std::min (end, b0), tD = .001, tS = .001, s = b;
            if (x.d1 == 0) { b = s = 0; } else { tD = b / dbs (x.d1); if (tD > 12) { b = b * 12 / tD; tD = 12; s = b; } else if (x.d2) { const double fl = std::min (end, 96.0 / (1 << sh)); if (b < fl) { s = fl; tS = (s - b) / dbs (x.d2); if (tS > 12) { s = b + (s - b) * 12 / tS; tS = 12; } } } }
            auto rel = [&] (double d) { return d >= end - .01 ? 0.f : (float) std::pow (10.0, -d / 20); }; const double tR = 80 / (steps (x.rr * 4 + 2 + rs) * .09375);
            put (op (i, oLevel), std::sqrt (amp)); put (op (i, oOut), o6[i]); put (op (i, oAtt), Dx::t2p (tA / .83)); put (op (i, oDec), Dx::t2p (std::max (.001, tD))); put (op (i, oBrk), rel (b)); put (op (i, oSlp), Dx::t2p (std::max (.001, tS))); put (op (i, oSus), rel (s)); put (op (i, oRel), Dx::t2p (tR)); put (ox (i, oxEG), 1); put (ox (i, oxRK), 1.f / (1 << (3 - x.rs)));
            static const float kv[8] = { 0, .5f, .61f, .73f, .85f, .97f, 1, 1 }; put (op (i, oVel), kv[x.kv]); put (op (i, oA), 1); put (op (i, oB), 0); put (op (i, oDet), (x.det - 3) * .8f); static const int wv[8] = { 0, 24, 5, 25, 26, 27, 28, 29 }; put (op (i, oWave), (float) wv[x.w]);
            if (x.fix) { put (op (i, oFixed), 1); put (op (i, oHz), (float) (std::log10 (fixed (x.rg, x.crs, x.fin) / .1) / 5)); } else { const double ra = ratio (x.crs, x.fin); if (ra < 1) { put (op (i, oCoarse), 0); put (op (i, oFine), (float) (ra / .5 - 1)); } else { const double w = std::floor (ra + .0005); put (op (i, oCoarse), (float) w); put (op (i, oFine), (float) std::max (0.0, ra / w - 1)); } }
            if (x.ls) { put (ox (i, oxKN), 60); put (ox (i, oxKH), -x.ls / 99.f * .33f); odd = true; }
            const float a0 = amp * o6[i]; if (a0 > big) { big = a0; att = p[op (i, oAtt)]; sus = p[op (i, oSus)]; }
            static const float am[4] = { 0, 23.9f, 47.8f, 95.6f }; const float ad = x.am ? 1 - std::pow (10.f, -am[g[9]] * g[5] / 99 / 20) : 0; if (ad > .01f && amp > 0 && sl_ < SLOTS) { const float lv = p[op (i, oLevel)]; put (op (i, oLevel), lv * (1 - .5f * ad)); put (mat (sl_, 0), sL1); put (mat (sl_, 2), (float) (dOpL + i)); put (mat (sl_, 3), -.5f * ad * lv); ++sl_; }
        }
        static const int shp[4] = { 2, 4, 1, 5 }; put (lfo (0, lShape), (float) shp[g[7]]); const float hz = .07f + 50 * std::pow (g[2] / 99.f, 2.15f); put (lfo (0, lRate), std::log (hz / .02f) / std::log (1500.f)); put (lfo (0, lMode), g[6] ? 1.f : 0.f); if (g[3]) put (lfo (0, lFade), Dx::t2p (std::pow (g[3] / 99.0, 2) * 5));
        static const float pr[8] = { 0, .05f, .1f, .2f, .5f, 1, 4, 7 }; put (P_L1P, std::sqrt (pr[g[8]] * g[4] / 99 / 12)); put (P_TRANS, (float) g[10] - 24); if (g[11]) put (P_VMODE, 1); approx += odd;
        Imported z; z.name = cleanName (nm); if (z.name.empty()) z.name = "No name"; z.cat = guessCat (z.name, att, sus); importLevel (q, z.cat); z.text = toText (p); return z;
    }
    bool blank() const { return std::strcmp (nm, "INIT VOICE") == 0 || (o[0].out | o[1].out | o[2].out | o[3].out) == 0; }
};

// ---------------------------------------------------------- op6program -----
// A small, careful reader for the tagged fields these files are made of.
struct Pb
{
    const uint8_t* b = nullptr; const uint8_t* e = nullptr; explicit operator bool() const { return b != nullptr; }
    static bool var (const uint8_t*& p, const uint8_t* e, uint64_t& v) { v = 0; for (int s = 0; s < 64; s += 7) { if (p >= e) return false; const uint8_t c = *p++; v |= (uint64_t) (c & 127) << s; if (c < 128) return true; } return false; }
    struct F { int id = 0, wt = 0; uint64_t v = 0; const uint8_t* sb = nullptr; const uint8_t* se = nullptr; Pb s() const { Pb x; x.b = sb; x.e = se; return x; } };
    bool next (const uint8_t*& p, F& f) const { uint64_t k; if (p >= e || ! var (p, e, k)) return false; f.id = (int) (k >> 3); f.wt = (int) (k & 7); f.sb = f.se = nullptr; f.v = 0; if (f.wt == 0) return var (p, e, f.v); if (f.wt == 5) { if (e - p < 4) return false; for (int i = 0; i < 4; ++i) f.v |= (uint64_t) p[i] << (8 * i); p += 4; return true; } if (f.wt == 1) { if (e - p < 8) return false; p += 8; return true; } if (f.wt == 2) { uint64_t n; if (! var (p, e, n) || n > (uint64_t) (e - p)) return false; f.sb = p; f.se = p + n; p += n; return true; } return false; }
    Pb sub (int id, int nth = 0) const { const uint8_t* p = b; F f; while (p && next (p, f)) if (f.id == id && f.wt == 2 && nth-- == 0) return f.s(); return {}; }
    float f32 (int id) const { const uint8_t* p = b; F f; float r = 0; while (p && next (p, f)) if (f.id == id && f.wt == 5) { const uint32_t u = (uint32_t) f.v; std::memcpy (&r, &u, 4); } return std::isfinite (r) ? r : 0; }
    int raw (int id) const { const uint8_t* p = b; F f; uint64_t r = 0; while (p && next (p, f)) if (f.id == id && f.wt == 0) r = f.v; return (int) r; }
    float fl (int id, int nth = 0) const { return sub (id, nth).f32 (1); }                                                              // a number parameter
    int in (int id, int nth = 0) const { const uint32_t r = (uint32_t) sub (id, nth).raw (1); return (int) (r >> 1) ^ -(int) (r & 1); }   // a whole number parameter
    bool bo (int id, int nth = 0) const { return sub (id, nth).raw (1) != 0; }
    std::string str (int id) const { const Pb s = sub (id); return s ? std::string ((const char*) s.b, (size_t) std::min<long> (200, (long) (s.e - s.b))) : std::string(); }
};
struct Op6
{
    Patch q; float* p = q.p; int slot = 0, lost = 0; int laneOf[16]; int lanes = 0; Op6() { std::fill (laneOf, laneOf + 16, -1); }
    void put (int i, float v) { p[i] = clampP (i, v); }
    int lane (int l) { if (laneOf[l] < 0 && lanes < LANES) laneOf[l] = lanes++; return laneOf[l]; }
    int source (int t) { switch (t) { case 20000: case 10000: return sEP; case 20001: case 10001: return sEF; case 20002: case 10002: return sEM; case 20003: case 20007: case 1003: return sL1; case 20004: case 20008: case 1004: return sL2; case 20005: case 20009: case 1005: return sL3; case 267: case 268: return sVel; case 266: return sKey; case 1: return sMW; case 259: case 260: return sAT; case 258: case 129: return sBend; case 273: case 274: case 275: case 276: return sRnd; default: break; } if (t >= 15000 && t < 15016) { const int l = lane (t - 15000); if (l >= 0) return sLane + l; } return 0; }
    void add (int src, int dst, float amt, int via = 0) { if (std::fabs (amt) < .003f) return; if (! src || slot >= SLOTS) { ++lost; return; } put (mat (slot, 0), (float) src); put (mat (slot, 1), (float) via); put (mat (slot, 2), (float) dst); put (mat (slot, 3), amt); ++slot; }
    struct M { int src, via; float amt; };
    std::vector<M> mods (const Pb& par) { std::vector<M> v; const Pb l = par.sub (2); const uint8_t* c = l.b; Pb::F f; while (c && l.next (c, f)) if (f.id == 1 && f.wt == 2 && v.size() < 16) { const Pb in = f.s().sub (2); const int t = f.s().sub (1).raw (1), vt = f.s().sub (3).raw (1); const float a = in.f32 (4); if (t && std::fabs (a) > 1e-4f) v.push_back ({ t, vt, a }); } return v; }
    static float sq (float semis, float full) { const float x = std::sqrt (std::min (1.f, std::fabs (semis) / full)); return semis < 0 ? -x : x; }
    static float pct (float x) { return clampf (x / 100, -1, 1); }

    static int wave (int t, int& approx)
    {
        switch (t) { case 0: return 15; case 1: case 7: return 0; case 2: case 8: return 2; case 4: return 13; case 3: case 10: return 3; case 5: return 14; case 9: case 19: return 1; case 6: return 17; case 11: return 16; case 96: return 23; case 97: return 16; case 17: return 13; case 18: return 14; case 20: return 13; case 21: return 18; case 22: return 8; default: break; }
        ++approx; if (t >= 23 && t <= 27) return 9; if (t == 28 || t == 29) return 7; if (t >= 30 && t <= 33) return 7; if (t >= 12 && t <= 16) return t % 2 ? 5 : 22; static const int o[6] = { 10, 9, 20, 13, 8, 14 }; return o[t % 6];
    }
    void adsr (const Pb& a, int A, int D, int S, int R) { put (A, Dx::t2p (a.fl (1))); put (D, Dx::t2p (a.fl (2))); put (S, a.fl (3) / 100); put (R, Dx::t2p (a.fl (4))); }

    void oper (const Pb& o, int i, int& approx, float& pe, float& pl, int& pn)
    {
        const Pb e = o.sub (2); put (op (i, oDly), 0); put (op (i, oAtt), Dx::t2p (e.fl (1))); put (op (i, oDec), Dx::t2p (e.fl (2))); const float s = clampf (e.fl (3) / 100, 0, 1); put (op (i, oBrk), s); put (op (i, oSus), s); put (op (i, oSlp), 0); put (op (i, oRel), Dx::t2p (e.fl (4))); put (op (i, oCrv), clampf (e.fl (6) / 10, 0, 1));
        put (op (i, oLevel), o.fl (15) / 100); put (op (i, oVel), std::fabs (o.fl (30)) / 100); for (auto& m : mods (o.sub (15))) add (source (m.src), dOpL + i, pct (m.amt), source (m.via));
        const Pb kt = o.sub (32); put (ox (i, oxKN), (float) kt.in (3)); put (ox (i, oxKL), clampf (kt.fl (1) / 100, -1, 1) * .5f); put (ox (i, oxKH), clampf (kt.fl (4) / 100, -1, 1) * .5f);
        const Pb pi = o.sub (21), pp = pi.sub (8); const float semi = 12.f * pp.in (1) + pp.in (2); if (! pi.bo (1)) { put (op (i, oFixed), 1); put (op (i, oHz), std::log10 (std::max (.1f, pi.fl (5)) / .1f) / 5); }
        else { const int c = pi.in (2); float ra = c >= 1 ? (float) c : std::pow (2.f, (float) (c - 1)); const float fi = pi.fl (3); if (fi > 0) ra *= fi; ra *= std::pow (2.f, semi / 12); if (ra < 1) { put (op (i, oCoarse), 0); put (op (i, oFine), clampf (ra / .5f - 1, 0, 1)); if (ra < .49f) ++approx; } else { const float w = std::floor (std::min (32.f, ra) + .0005f); put (op (i, oCoarse), w); put (op (i, oFine), clampf (ra / w - 1, 0, 1)); } }
        put (op (i, oDet), clampf (pi.fl (9), -50, 50)); float me = 0, ml = 0; for (auto& m : mods (pp.sub (3))) { const int s1 = source (m.src); if (s1 == sEP && ! m.via) me += m.amt / 100; else if (s1 == sL1 && ! m.via) ml += m.amt / 100; else add (s1, dOpP + i, sq (m.amt / 100, 36), source (m.via)); }
        if (p[op (i, oLevel)] > 0) { if (pn == 0) { pe = me; pl = ml; } else { if (std::fabs (me - pe) > .01f) { add (sEP, dOpP + i, sq (me - pe, 36)); } if (std::fabs (ml - pl) > .01f) add (sL1, dOpP + i, sq (ml - pl, 36)); } ++pn; }
        put (op (i, oWave), (float) wave (o.sub (22).in (1), approx)); put (op (i, oMix), 1);
        const int m = o.in (19); auto mode = [&] (int k, float a, float b, float mix, int ty) { put (op (i, oMode), (float) k); put (op (i, oA), a); put (op (i, oB), b); put (op (i, oMix), mix); put (ox (i, oxTy), (float) ty); };
        auto fty = [] (int t) { return t == 1 || t == 6 || t == 7 || t == 11 ? 1 : t == 2 || t == 8 || t == 9 ? 2 : t == 3 ? 3 : 0; };
        if (m == -1) put (op (i, oOn), 0);
        else if (m == 1) { const Pb x = o.sub (24); mode (1, x.fl (2) / 100, x.fl (1) / 100, 1, 0); }
        else if (m == 2) { const Pb x = o.sub (25); mode (4, x.fl (4) / 100, .3f + clampf (x.fl (2) / 100, -1, 1) * .5f, x.fl (7) / 100, 0); }
        else if (m == 3 || m == 4) { const Pb x = o.sub (26); mode (m == 3 ? 2 : 3, clampf ((x.fl (4) / 12 + 2) / 8, 0, 1), x.fl (5) / 100, m == 3 ? x.fl (2) / 100 : 1, fty (x.in (1))); }
        else if (m == 5)
        {
            const Pb x = o.sub (29); const float mx = x.fl (2) / 100; switch (x.in (1))
            {
                case 1: mode (9, clampf ((x.sub (3).fl (1) / 12 + 2) / 8, 0, 1), .5f + clampf (x.sub (3).fl (2) / 36, -.5f, .5f), mx, 0); break;
                case 2: { const float lo = x.sub (4).fl (1), hi = x.sub (4).fl (2); mode (9, .35f, .5f + clampf ((std::fabs (lo) > std::fabs (hi) ? lo : hi) / 36, -.5f, .5f), mx, std::fabs (lo) > std::fabs (hi) ? 1 : 2); break; }
                case 3: mode (8, clampf (.4f + x.sub (5).fl (1) / 72, 0, 1), x.sub (5).fl (2) / 100, mx, 0); break;
                case 4: mode (10, std::sqrt (clampf (x.sub (6).fl (1) / 40, 0, 1)), std::fabs (x.sub (6).fl (2)) / 100, mx, 0); ++approx; break;
                case 5: mode (5, std::fabs (x.sub (7).fl (2)) / 100, .6f, mx, x.sub (7).fl (2) < 0); break;
                case 6: mode (7, x.sub (8).fl (1) / 100, clampf (.3f + x.sub (8).fl (2) / 40, 0, 1), mx, 1); break;
                case 7: mode (7, x.sub (9).fl (1) / 100 * .7f, clampf (.3f + x.sub (9).fl (2) / 40, 0, 1), mx, 0); break;
                case 8: { const Pb d = x.sub (10); mode (6, clampf (1 - d.fl (1) / 48, 0, 1), clampf (1 - d.fl (2) / 24, 0, 1), mx, 0); ++approx; break; }
                case 9: mode (11, .5f, x.sub (11).fl (2) / 100, mx, x.sub (11).in (1) % 4); ++approx; break;
                case 10: mode (7, x.sub (12).fl (1) / 100 * .5f, .3f, mx, 2); ++approx; break;
                default: mode (9, .5f, .5f, mx, 0); break;
            }
        }
        else { mode (0, .5f, 0, 1, 0); const Pb x = o.sub (27); const float f = clampf (x.fl (1) / 100, 0, 1); put (route (i, i), f <= .75f ? f * f * .72f : .4f + (f - .75f) * 2.4f); put (op (i, oBend), clampf (std::fabs ((float) x.in (3)) / 100, 0, 1)); }
    }
    bool model (const Pb& m, int& approx)
    {
        const Pb os = m.sub (3), cm = m.sub (1); if (! os || ! os.sub (1)) return false; put (P_VEL, 0); put (P_DRIFT, 0);
        for (int e = 0; e < 3; ++e) { const Pb v = cm.sub (1, e); Pb a = v.sub (22); if (! a) a = v.sub (21); if (! a) a = v.sub (23); const int t = e == 0 ? 1 : e == 1 ? 0 : 2; if (a) adsr (a, eg (t, eA), eg (t, eD), eg (t, eS), eg (t, eR)); }
        for (int l = 0; l < 3; ++l) { const Pb v = cm.sub (1, 3 + l).sub (10); if (! v) continue; static const int sh[23] = { 1, 3, 2, 4, 0, 0, 1, 3, 2, 1, 1, 3, 3, 5, 5, 5, 6, 6, 6, 1, 3, 2, 4 }; const int w = v.in (1); put (lfo (l, lShape), (float) sh[w >= 0 && w < 23 ? w : 0]); put (lfo (l, lRate), std::log (std::max (.02f, v.fl (2)) / .02f) / std::log (1500.f)); put (lfo (l, lMode), v.sub (9).bo (1) ? 1.f : 0.f); put (lfo (l, lFade), v.fl (8) > .002f ? Dx::t2p (v.fl (8)) : 0.f); if (v.sub (10).bo (1)) { const Pb y = v.sub (10); static const float nb[26] = { 4, 2, 4.f / 3, 1, 2.f / 3, .5f, 1.f / 3, .25f, 1.f / 6, .125f, .375f, .75f, 1, 1.5f, 3, 8.f / 3, 6, 8, 16, 1.f / 12, 1, .1875f, 12, 16.f / 3, 32.f / 3, .09f }; const float be = nb[std::min (25, std::max (0, y.in (2)))] * std::max (1, y.in (3)); int bi = 4; float bd = 9; for (int k = 0; k < 11; ++k) { const float z = std::fabs (std::log2 (divBeats()[k] / be)); if (z < bd) { bd = z; bi = k; } } put (lfo (l, lSync), 1); put (lfo (l, lDiv), (float) bi); if (bd > .02f) ++approx; } }
        float pe = 0, pl = 0; int pn = 0; for (int i = 0; i < 6; ++i) { const Pb o = os.sub (1, i); if (o) oper (o, i, approx, pe, pl, pn); }
        const Pb pt = m.sub (6); for (auto& x : mods (pt.sub (3))) { const int s = source (x.src); if (s == sL1) pl += x.amt / 100; else if (s == sEP) pe += x.amt / 100; else add (s, dPitch, sq (x.amt / 100, 24), source (x.via)); }
        put (P_PENV, pe); if (pl < 0) add (sL1, dPitch, sq (pl, 24)); else put (P_L1P, std::sqrt (std::min (1.f, pl / 12)));
        // wiring
        if (os.bo (9)) { const Pb u = os.sub (4); for (int i = 0; i < 6; ++i) { const Pb r = u.sub (1, i); put (op (i, oOut), r.bo (1) ? 1.f : 0.f); for (int j = 0; j < 6; ++j) { const float v = clampf (std::fabs (r.fl (2 + j)) / 100, 0, 1); put (route (j, i), i == j ? std::max (p[route (i, i)], v * .7f) : v); } } }
        else { float r[36], o6[6]; const int a = std::min (39, std::max (0, os.in (2))); routesFrom (classicAlgos()[(size_t) a], r, o6); const float fb = clampf (std::fabs (os.fl (5)) / 100, 0, 1), fv = fb <= .75f ? fb * fb * .72f : .4f + (fb - .75f) * 2.4f; for (int i = 0; i < 6; ++i) { put (op (i, oOut), o6[i]); for (int j = 0; j < 6; ++j) if (i != j) put (route (i, j), r[i * 6 + j]); else if (r[i * 7] > 0) put (route (i, i), std::max (p[route (i, i)], fv)); } if (a == 3) put (route (3, 5), fb); if (a == 5) put (route (4, 5), fb); if (a == 33) put (route (4, 5), fb); }
        { const int ph = os.in (3); put (P_PHASE, ph == 1 ? 2.f : ph == 2 ? 1.f : 0.f); }
        // filter
        const Pb f = m.sub (4); const bool on = f.bo (2); const uint8_t* c = f.b; Pb::F x; while (c && f.next (c, x)) if (x.wt == 2 && x.id >= 10)
        {
            Pb g = x.s(); for (int k = 0; k < 3; ++k) { if (g.sub (2).f32 (1) != 0 && g.sub (4)) break; const Pb n = g.sub (1); if (! n) break; g = n; }
            int t = 1; switch (x.id) { case 10: case 12: case 33: case 27: case 20: case 41: case 48: t = 0; break; case 23: case 30: case 42: case 43: case 26: t = 2; break; case 22: case 28: t = 3; break; case 14: case 18: case 32: case 35: case 39: t = 4; break; case 13: case 21: case 29: case 34: t = 5; break; case 17: case 31: case 38: t = 6; break; case 15: case 19: case 36: case 40: t = 7; break; default: break; }
            const float n = g.fl (2); put (P_FON, on); put (P_FTYPE, (float) t); put (P_FCUT, std::log (440 * std::pow (2.f, (n - 69) / 12) / 20) / std::log (1000.f)); put (P_FRES, g.fl (3) / 100); put (P_FENV, 0); put (P_L2C, 0);
            for (auto& o : mods (g.sub (2))) { const int s = source (o.src); if (s == sEF && ! o.via) put (P_FENV, p[P_FENV] + o.amt / 119.6f); else if (s == sL2 && ! o.via) put (P_L2C, p[P_L2C] + o.amt / 59.8f); else add (s, dCut, o.amt / 119.6f, source (o.via)); } for (auto& o : mods (g.sub (3))) add (source (o.src), dRes, pct (o.amt), source (o.via));
            const Pb kt = cm.sub (1, 6).sub (30); const float in = g.sub (6).sub (1).sub (2).f32 (4); put (P_FKEY, clampf (kt.fl (8) * in / 60, 0, 1)); if (on && (t == 0 || t == 1) && n > 134 && p[P_FENV] == 0 && p[P_L2C] == 0) put (P_FON, 0); break;
        }
        const Pb am = m.sub (5); put (P_VEL, std::fabs (am.fl (2)) / 100); return true;
    }
    bool program (const Pb& pr, int& approx)
    {
        const Pb pa = pr.sub (3); if (! pa || ! pa.sub (3) || ! model (pa.sub (3), approx)) return false;
        const Pb v = pr.sub (5); if (v) { put (P_VMODE, v.in (1) == 1 ? (v.bo (21) || v.bo (2) ? 2.f : 1.f) : 0.f); put (P_UNI, (float) std::max (1, v.in (31))); put (P_UDET, std::sqrt (clampf (v.fl (32) / 90, 0, 1))); put (P_USPR, v.fl (34) / 100); }
        const Pb po = pa.sub (3).sub (6).sub (9); const int ge = po.in (6); if (ge > 0) { put (P_GLIDE, std::max (.01f, Dx::t2p (po.fl (5)))); put (P_GLEG, ge == 2); }
        const Pb mc = pr.sub (7); put (P_GATK, mc.fl (10) / 100 * .5f); put (P_GDEC, (mc.fl (11) + mc.fl (13)) / 200 * .8f); put (P_TRANS, (float) pr.in (11) + 12 * pr.in (16));
        // step sequencer
        const Pb sq_ = pr.sub (15).sub (10); static const int dv[13] = { 10, 10, 9, 8, 7, 6, 5, 4, 4, 3, 2, 1, 0 };
        if (sq_ && sq_.bo (15))
        {
            const Pb pp = sq_.sub (11); bool any = false; for (int s = 0; s < STEPS; ++s) { const Pb t = pp.sub (3, s); int n = 0; float ve = 0, ga = 0, of = 0; if (t) for (int k = 0; k < 6; ++k) if (t.bo (5, k)) { put (stepNote (s, n), (float) (t.in (1, k) - 60)); ve = std::max (ve, (float) t.in (2, k)); ga = std::max (ga, t.fl (4, k)); if (n == 0) of = t.fl (3, k); ++n; } put (step (s, 0), t.bo (6) && n > 0 ? 1.f : 0.f); if (n) { any = true; put (step (s, 2), ve / 127); put (step (s, 3), ga / 100); put (stepStart (s), of / 100); } }
            if (any) { put (P_SEQ, 1); put (P_AGATE, 1); put (P_ARATE, (float) dv[std::min (12, std::max (0, sq_.in (5)))]); put (P_SLEN, (float) sq_.in (7)); put (P_SWING, sq_.fl (6) / 50); static const int md[6] = { 0, 1, 2, 3, 0, 4 }; put (P_SMODE, (float) md[std::min (5, std::max (0, sq_.in (14)))]); }
        }
        if (sq_) for (int l = 0; l < 16; ++l) if (laneOf[l] >= 0) { const Pb ms = sq_.sub (12, l); for (int s = 0; s < STEPS; ++s) put (meowd::lane (laneOf[l], s), ms.sub (6, s).fl (1) / 100); }
        return true;
    }
    void arp (const Pb& a) { const Pb s = a.sub (10); if (! s || s.in (2) == 0) return; put (P_ARP, 1); put (P_LATCH, s.in (2) == 2); static const int md[8] = { 0, 1, 2, 2, 4, 3, 0, 3 }, dv[8] = { 9, 10, 9, 8, 7, 6, 5, 4 }; put (P_AMODE, (float) md[std::min (7, std::max (0, s.in (18)))]); put (P_AOCT, (float) s.in (13) + 1); if (p[P_SEQ] < .5f) put (P_ARATE, (float) dv[std::min (7, std::max (0, s.in (14)))]); put (P_AGATE, clampf (s.fl (7) / 100, .05f, 1)); }
};
inline void op6Item (const Pb& d, const std::string& type, const Pb& info, ImportResult& r)
{
    if (r.v.size() >= 1000) return; Op6 o; Pb pr, tr; std::string nm; int ap = 0; const bool perf = type.find ("Perf") != std::string::npos;
    if (perf) { nm = d.str (1); tr = d.sub (2).sub (10); pr = tr.sub (2); } else { pr = d; nm = d.str (1); }
    if (! pr || ! o.program (pr, ap)) return; if (tr) { o.arp (tr.sub (4)); o.put (P_TRANS, o.p[P_TRANS] + 12 * tr.in (5)); if (perf) o.put (P_TRANS, o.p[P_TRANS] + 12 * d.in (12) + d.in (13)); } if (cleanName (nm).empty() || nm == "Test Name") nm = pr.str (1); std::string in = info ? info.str (2) : std::string(); if (! cleanName (in).empty()) nm = in;
    Imported x; x.name = cleanName (nm); if (x.name.empty()) x.name = "No name"; const std::string ic = info ? info.str (5) + " " + info.str (6) : std::string(); int c = 0; for (int i = 0; i < 6; ++i) if (o.p[op (i, oOut)] > 0 && o.p[op (i, oLevel)] > .1f) { c = i; break; } o.put (P_SEQ, 0); x.cat = o.p[P_ARP] > .5f ? "Sequence" : guessCat (ic + " " + x.name, o.p[op (c, oAtt)], o.p[op (c, oSus)]); importLevel (o.q, x.cat); x.text = toText (o.p); r.v.push_back (x); r.approx += ap + o.lost > 0;
}
inline bool op6File (const uint8_t* b, size_t n, ImportResult& r)
{
    auto u32 = [&] (size_t a) { return a + 4 <= n ? (size_t) b[a] | (size_t) b[a + 1] << 8 | (size_t) b[a + 2] << 16 | (size_t) b[a + 3] << 24 : (size_t) -1; }; if (n < 16 || std::memcmp (b, "Korg", 4) != 0) return false;
    const size_t h = u32 (4); if (h > n - 8) return false; const Pb head { b + 8, b + 8 + h }; size_t at = 8 + h; struct T { std::string t; std::vector<Pb> v; }; std::vector<T> all; const uint8_t* c = head.b; Pb::F f;
    while (head.next (c, f)) if (f.id == 2 && f.wt == 2 && all.size() < 32) { T t; t.t = f.s().str (1); int k = std::max (1, f.s().raw (3)); while (k-- > 0) { const size_t s = u32 (at); if (s == (size_t) -1 || s > n - at - 4) break; t.v.push_back ({ b + at + 4, b + at + 4 + s }); at += 4 + s; } all.push_back (std::move (t)); }
    const std::vector<Pb>* info = nullptr; for (auto& t : all) if (t.t.find ("ObjectInfo") != std::string::npos) info = &t.v;
    for (auto& t : all) { const bool item = t.t.find ("Item") != std::string::npos || t.t.find ("Bank") != std::string::npos || t.t.find ("Storage") != std::string::npos; for (size_t i = 0; i < t.v.size(); ++i) { const Pb nf = info && i < info->size() ? (*info)[i] : Pb(); if (t.t.find ("Performance") != std::string::npos || t.t == "Program") op6Item (t.v[i], t.t, nf, r); else if (t.t == ".op6program" || t.t == ".op6performance") op6Item (t.v[i], t.v[i].sub (2).sub (10) ? "Performance" : "Program", nf, r); else if (item) { const uint8_t* z = t.v[i].b; Pb::F g; while (t.v[i].next (z, g)) if (g.wt == 2) { const Pb pf = g.s().sub (10), pg = g.s().sub (11); if (pf) op6Item (pf, "Performance", g.s().sub (1), r); else if (pg) op6Item (pg, "Program", g.s().sub (1), r); } } } }
    return true;
}

// ------------------------------------------------------------ .dx7x ------
// Presets of a well known software DX7: named values from 0 to 1 in plain text. The classic part is read, its own additions are not.
struct Ax
{
    const std::string& d; size_t from; int odd = 0;
    double get (const std::string& n, double def = 0) const { const std::string k = " " + std::to_string (n.size()) + " " + n + " "; const size_t a = d.find (k, from); if (a == std::string::npos || a + k.size() + 24 > d.size()) return def; const double v = std::atof (d.substr (a + k.size(), 20).c_str()); return std::isfinite (v) ? std::min (1.0, std::max (0.0, v)) : def; }
    int n (const std::string& k, int mx, double def = 0) const { return (int) std::lround (get (k, def) * mx); }
    void voice (uint8_t* u, const std::string& name)
    {
        std::memset (u, 0, 160); for (int o = 1; o <= 6; ++o)
        {
            uint8_t* q = u + (6 - o) * 21; const std::string s = "Op " + std::to_string (o) + " "; for (int k = 0; k < 4; ++k) { q[k] = (uint8_t) n (s + "EG Rate " + std::to_string (k + 1), 99); q[4 + k] = (uint8_t) n (s + "EG Level " + std::to_string (k + 1), 99); }
            q[8] = (uint8_t) n (s + "Level Scale Break Point", 99); q[9] = (uint8_t) n (s + "Level Scale Depth L", 99); q[10] = (uint8_t) n (s + "Level Scale Depth R", 99); q[11] = (uint8_t) n (s + "Level Scale Curve L", 3); q[12] = (uint8_t) n (s + "Level Scale Curve R", 3); q[13] = (uint8_t) n (s + "Key Rate Scale", 7); q[14] = (uint8_t) n (s + "Amp Mod Sens", 3); q[15] = (uint8_t) n (s + "Velocity Sens", 7);
            q[16] = get (s + "Osc On/Off", 1) > .5 ? (uint8_t) n (s + "Output Level", 99) : 0; q[18] = (uint8_t) std::min (31, std::max (0, n (s + "Freq Coarse", 65) - 1)); q[19] = (uint8_t) n (s + "Freq Fine", 99); q[20] = (uint8_t) std::min (14, std::max (0, 7 + (int) std::lround ((get (s + "Detune", .5) - .5) * 30))); odd += get (s + "Osc Wave") > .01 || get (s + "Osc Mode") > .01 || get (s + "EG Mode") > .01;
        }
        for (int k = 0; k < 4; ++k) { u[126 + k] = (uint8_t) n ("Pitch EG Rate " + std::to_string (k + 1), 99, 1); u[130 + k] = (uint8_t) n ("Pitch EG Level " + std::to_string (k + 1), 99, .50505); } if (get ("Pitch EG", 1) < .5) for (int k = 0; k < 4; ++k) u[130 + k] = 50;
        u[134] = (uint8_t) n ("Algorithm", 31); u[135] = (uint8_t) n ("Feedback", 7); u[136] = 1; u[137] = (uint8_t) n ("LFO 1 Rate", 99); u[138] = (uint8_t) n ("LFO 1 Delay", 99); u[139] = (uint8_t) n ("LFO 1 PMD", 99); u[140] = (uint8_t) n ("LFO 1 AMD", 99); u[141] = get ("LFO 1 Retrig") > .5; u[142] = (uint8_t) n ("LFO 1 Wave", 5); u[143] = 3; u[144] = (uint8_t) n ("Key Transpose", 48, .5);
        for (int k = 0; k < 10; ++k) u[145 + k] = k < (int) name.size() ? (uint8_t) (name[(size_t) k] & 127) : 32;
    }
};
inline bool axFile (const std::string& d, ImportResult& r)
{
    static const std::string m = "serialization::archive"; if (d.find (m) == std::string::npos || d.find (" 9 Algorithm ") == std::string::npos) return false;
    for (size_t a = d.find (m); a != std::string::npos && r.v.size() < 500;)
    {
        const size_t e = d.find (m, a + 10); const std::string part = d.substr (a, (e == std::string::npos ? d.size() : e) - a); a = e; if (part.find (" 9 Algorithm ") == std::string::npos) continue;
        std::string nm; { size_t p = m.size(); int skip = 5; while (skip-- > 0 && p < part.size()) p = part.find (' ', p + 1); if (p < part.size()) { const int n = std::atoi (part.c_str() + p); const size_t q = part.find (' ', p + 1); if (n > 0 && n < 200 && q != std::string::npos && q + 1 + (size_t) n < part.size()) nm = cleanName (part.substr (q + 1, (size_t) n)); } }
        Ax x { part, 0 }; uint8_t u[160]; x.voice (u, nm); if (Dx::blank (u)) continue; auto z = Dx::convert (u); if (! nm.empty()) z.name = nm; r.v.push_back (z); r.approx += x.odd > 0;
    }
    return true;
}

// ----------------------------------------------------------- any file -----
inline ImportResult importFile (const std::string& data)
{
    ImportResult r; const uint8_t* b = (const uint8_t*) data.data(); const size_t n = data.size(); uint8_t u[160]; int skipped = 0; const uint8_t* more = nullptr;
    auto take = [&] { u[155] = 0; if (Dx::blank (u)) { ++skipped; return; } if (r.v.size() < 2000) r.v.push_back (Dx::convert (u)); };
    auto take4 = [&] (Fx4& x) { if (x.blank()) { ++skipped; return; } if (r.v.size() < 2000) r.v.push_back (x.convert (r.approx)); };
    if (axFile (data, r)) { r.msg = r.v.empty() ? "That preset holds no sound" : ""; return r; }
    if (op6File (b, n, r)) { r.msg = r.v.empty() ? "This file has no opsix programs that can be read" : ""; return r; }
    bool sx = false; for (size_t a = 0; a + 6 < n;)
    {
        if (b[a] != 0xf0) { ++a; continue; } sx = true; if (b[a + 1] == 0x43 && (b[a + 2] & 0xf0) == 0)
        {
            if (b[a + 3] == 9 && a + 6 + 4096 <= n) { for (int k = 0; k < 32; ++k) { Dx::unpack (b + a + 6 + k * 128, u); take(); } a += 6 + 4096; continue; }
            if (b[a + 3] == 0 && a + 6 + 155 <= n) { std::memcpy (u, b + a + 6, 155); take(); a += 6 + 155; continue; }
            if (b[a + 3] == 4 && a + 6 + 4096 <= n) { for (int k = 0; k < 32; ++k) { Fx4 x; x.bank (b + a + 6 + k * 128); take4 (x); } a += 6 + 4096; continue; }
            if (b[a + 3] == 3 && a + 6 + 93 <= n) { Fx4 x; if (more) x.extra (more); more = nullptr; x.single (b + a + 6); take4 (x); a += 6 + 93; continue; }
            if (b[a + 3] == 0x7e && a + 16 + 23 <= n && std::memcmp (b + a + 6, "LM  8976AE", 10) == 0) { more = b + a + 16; a += 16 + 23; continue; }   // waves and fine tuning, sent just before the voice
        }
        ++a; while (a < n && b[a] != 0xf7 && b[a] != 0xf0) ++a;
    }
    if (r.v.empty() && ! sx && (n == 4096 || n == 4104 || n == 128 || (n > 4096 && n % 4096 == 0 && n <= 4096 * 64))) { bool ok = true; for (size_t i = 0; i < n && ok; ++i) ok = b[i] < 128; if (ok) for (size_t a = 0; a + 128 <= n - (n == 4104 ? 8 : 0); a += 128) { Dx::unpack (b + a, u); take(); } }
    if (r.v.empty()) r.msg = skipped ? "That bank only holds empty sounds" : sx ? "No FM sounds this synth can read in that SysEx file" : ""; return r;
}
}
