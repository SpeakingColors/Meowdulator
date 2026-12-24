// Presets for each effect block, taken over from the suite (Pawphet-800, MultiPaw, Meowximizer) plus a few of our own.
#pragma once
#include "Params.h"
namespace meowd
{
struct FxPreset { std::string name, tip; std::vector<std::pair<int, float>> v; };
enum FxBlock { bDrive, bEq, bOpto, bMotA, bMotB, bDelay, bReverb, bUp, bPaw, bLimit, NBLOCK };
// which knobs belong to a block: a preset resets these first
inline std::vector<int> blockIds (int b)
{
    std::vector<int> r; auto add = [&] (std::initializer_list<int> l) { for (int k : l) r.push_back (fx (k)); };
    switch (b)
    {
        case bDrive: add ({ xDrive, xTrans, xFuzz, xDrvMix }); break;
        case bEq: for (int k = 0; k < EQB * EQK; ++k) r.push_back (fx (xEq + k)); break;
        case bOpto: add ({ xOpPr, xOpGn, xOpMix, xOpMode }); break;
        case bMotA: add ({ xMTyA, xChoRate, xChoDepth, xMFbA, xMWdA, xMNoA, xChoMix }); break;
        case bMotB: add ({ xMTyB, xMRtB, xMDpB, xMFbB, xMWdB, xMNoB, xMMxB }); break;
        case bDelay: for (int k = xDlyType; k <= xDlyMix; ++k) r.push_back (fx (k)); add ({ xDlySync, xDlyMs, xDlyClr }); r.push_back (P_DHP); r.push_back (P_DLP); r.push_back (P_DSL); break;
        case bReverb: r.push_back (P_SHW); r.push_back (P_LXW); for (int k = xRevType; k <= xRevMix; ++k) r.push_back (fx (k)); for (int k = xRevColor; k <= xLexEarly; ++k) r.push_back (fx (k)); r.push_back (P_RSL); break;
        case bUp: add ({ xOtt }); break;
        case bPaw: r.push_back (P_DMK); r.push_back (P_DMO); add ({ xDmAmt, xDmMix }); for (int k = xMbX1; k < xLimPush; ++k) r.push_back (fx (k)); break;
        default: add ({ xLimPush, xLimCeil });
    }
    return r;
}
inline float cutOf (float hz) { return std::log (hz / 20) / 6.9077553f; }
inline float lfoKnob (float hz) { return std::min (1.f, std::max (0.f, std::log (hz / .05f) / std::log (160.f))); }
// a reverb setting from before the wet knobs
inline void oldReverbPairs (std::vector<std::pair<int, float>>& v)
{
    for (auto& x : v) if (x.first == P_SHW) return; Patch q; bool v1 = false; for (auto& x : v) { q.p[x.first] = x.second; v1 |= x.first == fx (xRevShim); } oldReverb (q.p, false, v1);
    for (int i : { fx (xRevShim), fx (xRevShim2), fx (xLexMix), fx (xRevMix), (int) P_SHW, (int) P_LXW }) { bool has = false; for (auto& x : v) if (x.first == i) { x.second = q.p[i]; has = true; } if (! has) v.push_back ({ i, q.p[i] }); }
}
// What each motion effect calls its knobs, which ones it uses, and where they start when you pick it.
struct Motion { const char* name; const char* kn[6]; float def[6]; const char* what; };   // rate, depth, feedback, width, voices, mix
inline const Motion& motion (int t)
{
    static const Motion m[9] = {
        { "Ensemble", { "Speed", "Depth", "", "", "", "Mix" }, { lfoKnob (.6f), .5f, 0, .7f, 3, .3f }, "Four chorus taps, the string machine sound." },
        { "Chorus", { "Speed", "Depth", "Feedback", "Stereo", "Voices", "Mix" }, { lfoKnob (.7f), .5f, 0, .7f, 3, .35f }, "One to seven moving copies. Feedback makes it ring." },
        { "Flanger", { "Speed", "Sweep", "Jet", "Stereo", "", "Mix" }, { lfoKnob (.15f), .7f, .55f, .5f, 3, .5f }, "Jet plane sweep. Negative Jet sounds hollow." },
        { "Phaser", { "Speed", "Sweep", "Peak", "Stereo", "Stages", "Mix" }, { lfoKnob (.35f), .6f, .45f, .5f, 4, .5f }, "Moving notches. More stages, more notches." },
        { "Tremolo", { "Speed", "Depth", "", "L / R", "", "Mix" }, { lfoKnob (5), .6f, 0, 0, 3, 1 }, "Volume pulses. L / R makes the two sides take turns." },
        { "Pan", { "Speed", "Swing", "", "", "", "Mix" }, { lfoKnob (.8f), .8f, 0, 1, 3, 1 }, "Swings the sound from side to side." },
        { "Rotary", { "Rotor", "Wobble", "", "Mics", "", "Mix" }, { lfoKnob (6), .5f, 0, .8f, 3, 1 }, "Spinning speaker. Low Rotor is slow, high is fast. Mics is how wide it is picked up." },
        { "Vibrato", { "Speed", "Depth", "", "L / R", "", "Mix" }, { lfoKnob (5.5f), .25f, 0, 0, 3, 1 }, "The pitch itself wobbles." },
        { "Detune", { "", "Cents", "", "Spread", "Copies", "Mix" }, { lfoKnob (.5f), .15f, 0, .85f, 2, .5f }, "Still copies, slightly out of tune. Wide without any movement." } };
    return m[t < 0 ? 0 : t > 8 ? 8 : t];
}
inline std::vector<FxPreset> makeFx (int b)
{
    using V = std::vector<std::pair<int, float>>; std::vector<FxPreset> r; auto add = [&] (const char* n, const char* t, V v) { r.push_back ({ n, t, std::move (v) }); }; auto F = [] (int k, float v) { return std::pair<int, float> (fx (k), v); };
    if (b == bDrive)
    {
        auto d = [&] (const char* n, const char* t, float a, float c, float e, float m) { add (n, t, { F (xDrive, a), F (xTrans, c), F (xFuzz, e), F (xDrvMix, m) }); };
        d ("Warm Touch", "A little tube, nothing more.", .2f, 0, 0, 1); d ("Lead Glow", "Tube and transistor for leads.", .3f, .2f, 0, 1); d ("Bass Weight", "Low end gets thicker.", .15f, .4f, 0, 1); d ("Acid Bite", "Screaming acid lines.", .45f, .15f, .15f, 1); d ("Hoover Dirt", "Rave hoovers with grit.", .4f, .35f, .2f, 1); d ("Hardstyle Edge", "Pushed hard, still clear.", .55f, .3f, .1f, .8f); d ("Parallel Fuzz", "Fuzz under the clean sound.", 0, 0, .7f, .35f); d ("Kick Crusher", "For kicks and low hits.", .6f, .6f, 0, 1); d ("Nasty Stack", "All three past half. Wild.", .7f, .7f, .6f, 1);
    }
    else if (b == bEq)
    {
        struct Q { int ty; float hz, g, q; int sa = 0; float am = 0; float th = 99, dg = 0; };   // up to four bands
        auto e = [&] (const char* n, const char* t, std::initializer_list<Q> l) { V v; int i = 0; for (auto& x : l) { v.push_back ({ eqp (i, qOn), 1.f }); v.push_back ({ eqp (i, qTy), (float) x.ty }); v.push_back ({ eqp (i, qF), cutOf (x.hz) }); v.push_back ({ eqp (i, qG), x.g }); v.push_back ({ eqp (i, qQ), x.q }); if (x.sa) { v.push_back ({ eqp (i, qSa), (float) x.sa }); v.push_back ({ eqp (i, qAm), x.am }); } if (x.th < 90) { v.push_back ({ eqp (i, qDy), 1.f }); v.push_back ({ eqp (i, qTh), x.th }); v.push_back ({ eqp (i, qDg), x.dg }); } ++i; } add (n, t, std::move (v)); };
        enum { PK, LS, HS, LC, HC, NO, FO };
        e ("Lead Clean", "Mud out, air in.", { { LC, 130, 0, .71f }, { PK, 350, -2.5f, 1 }, { HS, 9000, 2, .71f } }); e ("Lead Presence", "Steps forward in the mix.", { { LC, 140, 0, .71f }, { PK, 2800, 3, .9f }, { HS, 8000, 2, .71f } }); e ("Lead Soft Top", "Takes the edge off.", { { LC, 120, 0, .71f }, { HC, 11000, 0, .71f }, { PK, 3500, -2, 1.2f } });
        e ("Hoover De-Harsh", "Dips only when the bite gets loud.", { { LC, 100, 0, .71f }, { PK, 3200, 0, 2, 0, 0, -26, -6 }, { HS, 9000, 1.5f, .71f } }); e ("Bass Tight", "Firm low end.", { { LC, 30, 0, .71f }, { LS, 80, 2, .71f }, { PK, 300, -3, 1.1f }, { HC, 6000, 0, .71f } }); e ("Bass Sub Boost", "More floor.", { { LC, 24, 0, .71f }, { LS, 60, 4, .71f }, { PK, 250, -2, 1 }, { HC, 4000, 0, .71f } });
        e ("Bass Fat Cat", "Low band with fat saturation.", { { LC, 28, 0, .71f }, { PK, 110, 2, 1, 6, .35f }, { PK, 300, -2, 1 } }); e ("Mid Scoop", "Hollow middle for pads.", { { PK, 600, -5, .8f } }); e ("Pad Wide Air", "Light and open.", { { LC, 200, 0, .71f }, { PK, 500, -2, 1 }, { HS, 8000, 3, .71f } }); e ("Telephone", "Small speaker.", { { LC, 400, 0, .71f }, { HC, 3200, 0, .71f }, { PK, 1400, 4, 1.5f } }); e ("Warm Lead", "Tube colour in the mids.", { { LC, 120, 0, .71f }, { PK, 2500, 2, 1, 2, .4f } }); e ("Vowel Ah", "Talks a little.", { { FO, 700, 6, 2 } });
    }
    else if (b == bOpto)
    {
        auto o = [&] (const char* n, const char* t, int m, float pr, float g, float mix) { add (n, t, { F (xOpMode, (float) m), F (xOpPr, pr), F (xOpGn, g), F (xOpMix, mix) }); };
        o ("Thick Supersaw", "Your supersaw thickener: 2 to 3 dB of slow, smooth levelling on big chords.", 0, 22, 50, 1); o ("Lead Thicken", "A bit firmer, some clean sound mixed in.", 0, 30, 54, .85f); o ("Thick Lead Heavy", "Limit mode holds every note at the same weight.", 1, 32, 56, 1); o ("Bass Smooth", "Evens out bass notes.", 0, 35, 52, 1); o ("Pad Level", "Barely there.", 0, 15, 50, 1); o ("Limit Squash", "Hard, for effect.", 1, 40, 58, .7f); o ("Parallel Thick", "Heavy squeeze under the clean sound.", 0, 55, 60, .45f);
    }
    else if (b == bMotA || b == bMotB)
    {
        const bool B = b == bMotB; auto m = [&] (const char* n, const char* t, int ty, float hz, float d, float fb, float w, float vo, float mix) { add (n, t, { F (B ? xMTyB : xMTyA, (float) ty), F (B ? xMRtB : xChoRate, lfoKnob (hz)), F (B ? xMDpB : xChoDepth, d), F (B ? xMFbB : xMFbA, fb), F (B ? xMWdB : xMWdA, w), F (B ? xMNoB : xMNoA, vo), F (B ? xMMxB : xChoMix, mix) }); };
        m ("90s Trance", "Classic wide trance lead.", 0, 1, .5f, 0, .7f, 3, .22f); m ("Lush Slow", "Big slow ensemble.", 0, .18f, .6f, 0, .7f, 3, .3f); m ("Wide Seven", "Seven voices, very wide.", 1, .4f, .45f, 0, 1, 7, .4f); m ("Subtle", "Just a hint.", 1, .5f, .25f, 0, .6f, 2, .2f); m ("Jet Sweep", "Slow and deep flanger.", 2, .08f, .85f, .7f, .5f, 3, .5f); m ("Hoover Flange", "Hollow and nasty.", 2, .3f, .6f, -.75f, .4f, 3, .45f); m ("Space Phaser", "Twelve stages, slow.", 3, .12f, .75f, .5f, .6f, 7, .5f); m ("Funk Phaser", "Four stages, quicker.", 3, .9f, .6f, .3f, .2f, 2, .5f);
        m ("Trem Pulse", "Soft volume pulse.", 4, 5, .5f, 0, 0, 3, 1); m ("Side to Side", "Auto pan.", 5, .6f, .8f, 0, 1, 3, 1); m ("Rotary Slow", "Organ speaker, slow.", 6, .8f, .5f, 0, .8f, 3, 1); m ("Rotary Fast", "Organ speaker, fast.", 6, 6.5f, .6f, 0, .8f, 3, 1); m ("Singer", "Gentle vibrato.", 7, 5.5f, .2f, 0, 0, 3, 1); m ("Hard Dance Wide", "Two still copies, wide.", 8, .5f, .12f, 0, 1, 2, .45f);
    }
    else if (b == bDelay)
    {
        auto d = [&] (const char* n, const char* t, int ty, int dv, float mix, float fb, float tone, V more = {}) { V v { F (xDlyType, (float) ty), F (xDlyDiv, (float) dv), F (xDlyMix, mix), F (xDlyFb, fb), F (xDlyTone, tone) }; for (auto& x : more) v.push_back (x); add (n, t, std::move (v)); };
        d ("Wide Ping Lead", "Left, right, left.", 2, 3, .25f, .34f, .4f); d ("Dotted Echo", "The trance classic.", 0, 2, .3f, .4f, .5f); d ("Octave Echo", "Each echo an octave up.", 0, 3, .35f, .55f, .6f, { F (xDlyShift, 12), F (xDlyShim, .7f) }); d ("Rising Stairs", "Climbs away.", 0, 3, .35f, .6f, .45f, { F (xDlyShift, 12), F (xDlyShim, .6f) }); d ("Tape Echo", "Dark and wobbly.", 1, 1, .3f, .45f, .35f, { F (xDlyMod, .5f) }); d ("Chorus Echo", "Moving echoes.", 3, 3, .3f, .45f, .6f, { F (xDlyMod, .5f) }); d ("Reverse Echo", "Backwards.", 4, 3, .4f, .4f, .6f); d ("Ducked Dotted", "Steps aside while you play.", 0, 2, .4f, .5f, .55f, { F (xDlyDuck, .7f) }); d ("Eurodance Slap", "Short and busy.", 0, 0, .3f, .6f, .5f);
        auto cut = [] (float hz) { return std::log10 (hz / 20) / 3; }; V a { { P_DHP, cut (300) }, { P_DLP, cut (4500) }, { P_DSL, 2 } }, k { { P_DHP, cut (180) }, { P_DLP, cut (9000) }, { P_DSL, 2 } }, h { { P_DHP, cut (600) }, { P_DLP, cut (2600) }, { P_DSL, 2 } };
        d ("Behind the Lead", "Echoes cut top and bottom, so the lead stays in front.", 2, 2, .32f, .42f, .7f, a); d ("Clear of the Kick", "Full echoes, nothing under 180 Hz.", 2, 3, .28f, .4f, .75f, k); d ("Phone Line", "Thin echoes from another room.", 0, 3, .4f, .5f, .7f, h);
    }
    else if (b == bReverb)
    {
        auto w = [&] (const char* n, const char* t, int ty, float mix, float dec, V more = {}) { V v { F (xRevType, (float) ty), F (xRevMix, mix), F (xRevDecay, dec) }; for (auto& x : more) v.push_back (x); add (n, t, std::move (v)); }; auto C = [&] (int k, float hz) { return F (k, cutOf (hz)); };
        w ("Trance 90s Pro", "Short bright plate that stays out of the way.", 0, .1f, .5f, { C (xRevHp, 400), C (xRevDamp, 7000) }); w ("Shimmer Pad Bloom", "Glowing octaves.", 1, .4f, .75f, { F (xRevSize, 1.2f), F (xRevShim, .45f), C (xRevHp, 200), C (xRevLp, 9000) }); w ("Hoover Lead Tail", "Your long dark lead tail.", 1, .23f, .92f, { F (xRevPre, 200), C (xRevHp, 290), C (xRevLp, 4950) }); w ("Octave Up Cathedral", "Huge.", 1, .45f, .9f, { F (xRevSize, 1.5f), F (xRevPre, 60), F (xRevShim, .6f), F (xRevSt2, 7), F (xRevShim2, .25f), C (xRevHp, 250), C (xRevLp, 8000) });
        w ("Plate Hit", "For stabs and drums.", 0, .3f, .25f, { C (xRevHp, 150), C (xRevLp, 12000) }); w ("Velvet Wash", "Soft cloud.", 2, .35f, .7f, { F (xRevMod, .6f), F (xRevColor, .2f), C (xRevHp, 180), C (xRevLp, 10000) }); w ("Down Drone", "Octave down, for intros.", 1, .5f, .85f, { F (xRevSize, 1.4f), F (xRevSt, -12), F (xRevShim, .5f), C (xRevHp, 120), C (xRevLp, 5000) }); w ("Big Room Short", "Arena, cut short.", 5, .25f, .35f, { C (xRevHp, 200), C (xRevLp, 9000) }); w ("Tight Room", "Small and close.", 3, .2f, .3f, { F (xRevPre, 5), C (xRevHp, 150) });
        w ("Surf Spring", "Drippy.", 6, .3f, .5f, { F (xRevSpec, .6f) }); w ("Gated 80s", "Big, then gone.", 7, .4f, .6f, { F (xRevSpec, .4f) }); w ("Reverse Swell", "Sucks into the note.", 8, .4f, .6f, { F (xRevSpec, .5f) });
        auto L = [&] (const char* n, const char* t, int mo, float bl, float mix, float dec, float size, V more = {}) { V v { F (xRevMix, mix), F (xRevDecay, dec), F (xRevSize, size), F (xLexMix, bl), F (xLexMode, (float) mo) }; for (auto& x : more) v.push_back (x); add (n, t, std::move (v)); };
        L ("Lexicat Large Hall", "Rich and deep.", 0, 1, .3f, .68f, 1.4f, { F (xRevPre, 25), F (xLexBass, 1.4f), F (xLexShape, .55f), F (xLexSpread, .55f), F (xLexDiff, .55f), F (xLexSpin, .55f), F (xLexWander, .65f) }); L ("Lexicat Random Bloom", "Never sits still.", 1, 1, .3f, .82f, 1.5f, { F (xRevPre, 40), F (xLexBass, 1.5f), F (xLexShape, .7f), F (xLexSpread, .7f), F (xLexDiff, .7f), F (xLexSpin, .7f), F (xLexWander, .8f) }); L ("Lexicat Tight Plate", "Dense and quick.", 2, 1, .25f, .3f, .6f, { F (xLexShape, 0), F (xLexSpread, .1f), F (xLexDiff, 1), F (xLexSpin, .3f), F (xLexWander, .2f), F (xLexEarly, .15f) });
        L ("Lexicat Shimmer", "Both reverbs with octaves.", 1, .6f, .35f, .85f, 1.5f, { F (xRevPre, 50), F (xRevShim, .5f), F (xLexBass, 1.3f), F (xLexShape, .6f), F (xLexSpread, .6f), F (xLexSpin, .6f), F (xLexWander, .7f) }); L ("Lexicat Chamber", "Warm and close.", 3, 1, .28f, .5f, 1, { F (xLexEarly, .6f) }); L ("Lexicat Small Room", "Adds a space, not a tail.", 4, 1, .2f, .35f, 1, { F (xLexEarly, .7f) });
    }
    else if (b == bUp) { add ("Light", "Enough for a bright lead.", { F (xOtt, .15f) }); add ("Medium", "Clearly modern.", { F (xOtt, .3f) }); add ("Big", "Very dense.", { F (xOtt, .45f) }); add ("Full Squash", "The overdone one.", { F (xOtt, .7f) }); }
    else if (b == bPaw)
    {
        // each band: threshold, ratio, gain, limit. Amount at 50% leaves the thresholds as written.
        struct Bd { float t, r, g = 0, l = 0; }; auto M = [&] (const char* n, const char* t, float mix, float x1, float x2, float x3, Bd a, Bd c, Bd d, Bd e, float atk = 1, float rel = 1, float mk = 1) { V v { { P_DMK, mk }, { P_DMO, 0 }, F (xDmAmt, .5f), F (xDmMix, mix), F (xMbX1, cutOf (x1)), F (xMbX2, cutOf (x2)), F (xMbX3, cutOf (x3)), F (xMbAtk, atk), F (xMbRel, rel) }; const Bd bd[4] = { a, c, d, e }; for (int k = 0; k < 4; ++k) { v.push_back ({ mbp (k, 0), bd[k].t }); v.push_back ({ mbp (k, 1), 1 - 1 / bd[k].r }); v.push_back ({ mbp (k, 2), bd[k].g }); v.push_back ({ mbp (k, 3), bd[k].l }); } add (n, t, std::move (v)); };
        M ("Trance Master 2", "Your trance master: low band untouched, the other three held hard, 75% mix.", .75f, 113, 1374, 8152, { 0, 1 }, { -25, 4.6f }, { -24, 2.83f }, { -25, 5.75f }); M ("Gentle Glue", "Holds the layers together.", .5f, 113, 1374, 8152, { -22, 1.8f }, { -22, 1.8f }, { -22, 1.8f }, { -24, 1.8f }, 1.4f, 1.6f, .7f); M ("Loud Lead", "In your face.", .8f, 113, 1374, 8152, { -26, 3 }, { -28, 4.6f }, { -28, 3.5f }, { -28, 5 }); M ("Hard Dance Slam", "Dense and loud.", .9f, 100, 450, 4800, { -30, 5 }, { -31, 5 }, { -31, 4.5f }, { -32, 5.75f }, .7f); M ("Highs Tamer", "Only calms the top.", 1, 120, 1200, 6500, { 0, 1 }, { 0, 1 }, { -24, 2.5f }, { -26, 4.5f, 0, -4 }, 1, 1, .2f);
        M ("Master Glue", "Low ratios, slow.", 1, 120, 2800, 9000, { -22, 1.5f }, { -22, 1.8f }, { -22, 1.6f }, { -22, 1.5f }, 2, 1.5f, .7f); M ("New York Parallel", "Crushed copy under the clean sound.", .35f, 110, 500, 5000, { -26, 6 }, { -26, 6 }, { -26, 6 }, { -26, 6 }, .4f, 1, .7f); M ("Lead Tamer", "Mids and highs stay in line.", 1, 250, 1500, 4500, { 0, 1 }, { -20, 3 }, { -20, 4 }, { -24, 3 }, 1, 1, .3f); M ("Low End Control", "Keeps the sub steady.", 1, 90, 1000, 8000, { -26, 6, 1, -1 }, { -14, 1.5f }, { 0, 1 }, { 0, 1 }, 1, 1, .5f); M ("Squash And Release", "Pumps on purpose.", .55f, 100, 450, 4500, { -34, 10 }, { -34, 10 }, { -34, 10 }, { -34, 10 }, .15f, .7f, .6f);
    }
    else { add ("Clean", "Only catches peaks.", { F (xLimPush, 0), F (xLimCeil, -.3f) }); add ("Louder", "3 dB more.", { F (xLimPush, 3), F (xLimCeil, -.3f) }); add ("Loud", "6 dB more, still clean.", { F (xLimPush, 6), F (xLimCeil, -.3f) }); add ("Brick", "Dense and flat.", { F (xLimPush, 10), F (xLimCeil, -.5f) }); add ("Headroom", "Leaves 3 dB for your mix.", { F (xLimPush, 0), F (xLimCeil, -3) }); }
    if (b == bReverb) for (auto& x : r) oldReverbPairs (x.v);
    return r;
}
inline const std::vector<FxPreset>& fxPresets (int b) { static const std::vector<std::vector<FxPreset>> all = [] { std::vector<std::vector<FxPreset>> a; for (int k = 0; k < NBLOCK; ++k) a.push_back (makeFx (k)); return a; }(); return all[(size_t) b]; }
}
