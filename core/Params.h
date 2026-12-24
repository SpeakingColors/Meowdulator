// Meowdulator parameter table: one list drives the engine, the plugin parameters and the window.
#pragma once
#include "Riffs.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
namespace meowd
{
constexpr int OPS = 6, SLOTS = 12, STEPS = 16, LANES = 4;
enum OpP { oOn, oMode, oWave, oBend, oCoarse, oFine, oDet, oFixed, oHz, oLevel, oOut, oPan, oA, oB, oMix, oVel, oKey, oDly, oAtt, oDec, oBrk, oSlp, oSus, oRel, oCrv, oLoop, OPN };
enum EgP { eA, eD, eS, eR, eLoop, EGN };
enum LfoP { lShape, lRate, lSync, lDiv, lMode, lFade, LFN };
enum Pid
{
    P_OP = 0, P_ROUTE = P_OP + OPS * OPN, P_VMODE = P_ROUTE + OPS * OPS,
    P_POLY, P_UNI, P_UDET, P_USPR, P_GLIDE, P_GLEG, P_DRIFT, P_BEND, P_OCT, P_PHASE, P_VEL, P_FMAMT, P_GATK, P_GDEC, P_VOL, P_TRIM, P_TUNE, P_QUAL,
    P_FON, P_FTYPE, P_FCUT, P_FRES, P_FDRV, P_FENV, P_FKEY, P_FVEL,
    P_EG, P_PENV = P_EG + 3 * EGN, P_LFO, P_L1P = P_LFO + 3 * LFN, P_L2C, P_MACRO,
    P_MAT = P_MACRO + 4, P_ARP = P_MAT + SLOTS * 4, P_AMODE, P_AOCT, P_ARATE, P_AGATE, P_SWING, P_LATCH,
    P_SEQ, P_SLEN, P_SMODE, P_LSMOOTH, P_STEP = P_LSMOOTH + LANES, P_LANE = P_STEP + STEPS * 4, P_FX = P_LANE + LANES * STEPS
};
enum FxP { xDrive, xTrans, xFuzz, xDrvMix, xChoRate, xChoDepth, xChoMix, xDlyType, xDlyDiv, xDlyFb, xDlyTone, xDlyWide, xDlyMod, xDlyDuck, xDlyShim, xDlyShift, xDlyMix,
           xRevType, xRevSize, xRevDecay, xRevDamp, xRevPre, xRevMod, xRevShim, xRevHp, xRevLp, xRevMix, xOpPr, xOpGn, xOpMix, xOtt, xDmAmt, xDmMix,
           xMTyA, xMFbA, xMWdA, xMNoA, xMTyB, xMRtB, xMDpB, xMFbB, xMWdB, xMNoB, xMMxB, xDlySync, xDlyMs, xDlyClr, xRevColor, xRevLevel, xRevSt, xRevShim2, xRevSt2, xRevSpec,
           xLexMix, xLexMode, xLexBass, xLexX, xLexShape, xLexSpread, xLexDiff, xLexSpin, xLexWander, xLexEarly, xOpMode, xMbX1, xMbX2, xMbX3, xMbAtk, xMbRel, xMb, xLimPush = xMb + 16, xLimCeil,
           xEq, EQB = 8, EQK = 10, FXN = xEq + EQB * EQK };
enum EqK { qOn, qTy, qF, qG, qQ, qDy, qTh, qDg, qSa, qAm };
constexpr int MORE = 5, NOFF = -25;   // extra notes per step; -25 means no note
constexpr int P_XN = P_FX + FXN, P_SST = P_XN + STEPS * MORE, P_OX = P_SST + STEPS, OXN = 6, P_TRANS = P_OX + 6 * OXN, P_FBR = P_TRANS + 1, P_SCALE = P_FBR + 1, P_SROOT = P_SCALE + 1, P_SCT = P_SROOT + 1, P_MOUT = P_SCT + 12, P_SAFE = P_MOUT + 1, P_XON = P_SAFE + 1, P_MPE = P_XON + 9, P_PLAY = P_MPE + 1, P_MEL = P_PLAY + 1, P_SCENE = P_MEL + 1, P_ACC = P_SCENE + 1, P_SACC = P_ACC + 1, P_SSLD = P_SACC + STEPS, P_DHP = P_SSLD + STEPS, P_DLP = P_DHP + 1, P_DSL = P_DLP + 1, P_RSL = P_DSL + 1, P_SHW = P_RSL + 1, P_LXW = P_SHW + 1, P_DMK = P_LXW + 1, P_DMO = P_DMK + 1, NP = P_DMO + 1;
enum OxP { oxTy, oxKN, oxKL, oxKH, oxRK, oxEG };   // later additions per operator, kept at the end so old ids stay put
inline int ox (int i, int k) { return P_OX + i * OXN + k; }
enum XOn { onDrive, onEq, onOpto, onMotA, onMotB, onDelay, onReverb, onUp, onPaw };
inline int op (int i, int k) { return P_OP + i * OPN + k; }
inline int route (int from, int to) { return P_ROUTE + from * OPS + to; }   // from == to is the operator's own feedback
inline int eg (int e, int k) { return P_EG + e * EGN + k; }
inline int lfo (int l, int k) { return P_LFO + l * LFN + k; }
inline int mat (int s, int k) { return P_MAT + s * 4 + k; }
inline int step (int s, int k) { return P_STEP + s * 4 + k; }
inline int stepNote (int s, int n) { return n == 0 ? P_STEP + s * 4 + 1 : P_XN + s * MORE + n - 1; }   // up to six notes
inline int stepStart (int s) { return P_SST + s; }
inline int lane (int l, int s) { return P_LANE + l * STEPS + s; }
inline int fx (int k) { return P_FX + k; }
inline int eqp (int b, int k) { return P_FX + xEq + b * EQK + k; }
inline int mbp (int b, int k) { return P_FX + xMb + b * 4 + k; }   // threshold, ratio, gain, limit

enum Unit { U_PCT, U_NUM, U_INT, U_TIME, U_CUT, U_HZ, U_CENT, U_SEMI, U_LFO, U_PAN, U_DB, U_MS, U_BI, U_RATIO, U_X, U_FHZ, U_NOTE, U_KS };
struct Info { std::string id, name, tip; float mn = 0, mx = 1, def = 0; bool integer = false; Unit unit = U_PCT; std::vector<std::string> ch; bool autom = true; };

inline std::vector<std::string> split (const char* s) { std::vector<std::string> v; std::string c; for (; *s; ++s) if (*s == '|') { v.push_back (c); c.clear(); } else c += *s; v.push_back (c); return v; }
#define MD_MODES "FM|Ring|Filter|Filter FM|Fold|Comb|Crush|Drive|Phaser|EQ|Echo|Shaper"
#define MD_WAVES "Sine|Triangle|Saw|Square|Pulse 25|Half Sine W3|Full Sine|Organ|Hollow|Bell|Glass|Aah|Meow|Saw 5|Square 3|Sine 8-bit|Noise|Pitched Noise|Twin Sine|Fifth|Pulse 12|Ooh|Quarter Sine|Pink Noise|Pinch W2|Half Pinch W4|Quick Sine W5|Quick Pinch W6|Two Humps W7|Two Pinches W8|Parabola|Folded Sine|Vowel Sine"
#define MD_DIVS "4 bars|2 bars|1 bar|1/2|1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32"
#define MD_SRCS "None|EG Filter|EG Pitch|EG Mod|LFO 1|LFO 2|LFO 3|Velocity|Key|Mod Wheel|Aftertouch|Bend|Random|Lane 1|Lane 2|Lane 3|Lane 4|Macro 1|Macro 2|Macro 3|Macro 4|Slide"
#define MD_DSTS "None|Pitch|Op 1 Pitch|Op 2 Pitch|Op 3 Pitch|Op 4 Pitch|Op 5 Pitch|Op 6 Pitch|Op 1 Level|Op 2 Level|Op 3 Level|Op 4 Level|Op 5 Level|Op 6 Level|Op 1 Bend|Op 2 Bend|Op 3 Bend|Op 4 Bend|Op 5 Bend|Op 6 Bend|Op 1 Tone|Op 2 Tone|Op 3 Tone|Op 4 Tone|Op 5 Tone|Op 6 Tone|FM Amount|Feedback|Cutoff|Resonance|Volume|Pan|LFO 1 Rate|LFO 2 Rate|LFO 3 Rate|Unison Detune|FX Drive|FX Chorus|FX Delay|FX Reverb|Decay"
enum Src { sNone, sEF, sEP, sEM, sL1, sL2, sL3, sVel, sKey, sMW, sAT, sBend, sRnd, sLane, sMacro = sLane + 4, sSlide = sMacro + 4, NSRC };
enum Dst { dNone, dPitch, dOpP, dOpL = dOpP + 6, dOpB = dOpL + 6, dOpT = dOpB + 6, dFM = dOpT + 6, dFb, dCut, dRes, dVol, dPan, dL1, dL2, dL3, dUni, dXDrv, dXCho, dXDly, dXRev, dDec, NDST };
inline const float* divBeats() { static const float d[] = { 16, 8, 4, 2, 1, 2.f / 3, .5f, 1.f / 3, .25f, 1.f / 6, .125f }; return d; }

inline float envSec (float x) { return 0.001f * std::pow (12000.f, x); }        // 1 ms to 12 s
inline float cutHz (float x) { return 20.f * std::pow (1000.f, x); }            // 20 Hz to 20 kHz
inline float lfoHz (float x) { return 0.02f * std::pow (1500.f, x); }           // 0.02 to 30 Hz
inline float fixHz (float x) { return 0.1f * std::pow (100000.f, x); }          // 0.1 Hz to 10 kHz
inline float ratioOf (float coarse, float fine) { return (coarse < .5f ? .5f : coarse) * (1.f + fine); }

inline const std::vector<Info>& table()
{
    static const std::vector<Info> t = []
    {
        std::vector<Info> v ((size_t) NP);
        auto f = [&] (int i, std::string id, std::string name, float mn, float mx, float def, Unit u, std::string tip) { auto& x = v[(size_t) i]; x.id = id; x.name = name; x.mn = mn; x.mx = mx; x.def = def; x.unit = u; x.tip = tip; x.integer = u == U_INT; };
        auto c = [&] (int i, std::string id, std::string name, const char* ch, int def, std::string tip) { auto& x = v[(size_t) i]; x.id = id; x.name = name; x.ch = split (ch); x.mn = 0; x.mx = (float) x.ch.size() - 1; x.def = (float) def; x.unit = U_INT; x.integer = true; x.tip = tip; };
        const char* OO = "Off|On";
        for (int i = 0; i < OPS; ++i)
        {
            const std::string p = "o" + std::to_string (i + 1), n = "Op " + std::to_string (i + 1) + " ";
            c (op (i, oOn), p + "on", n + "On", OO, 1, "Switches this operator on or off.");
            c (op (i, oMode), p + "mode", n + "Mode", MD_MODES, 0, "What this operator does with whatever is patched into it. FM bends its phase, Ring multiplies, Filter runs it through a filter that follows the note, Filter FM shakes that filter at audio speed, Fold wraps the wave over itself, Comb is a tuned string-like resonator, Crush lowers rate and bits, Drive saturates, Phaser moves notches through the sound, EQ lifts or cuts around the note, Echo repeats it within milliseconds, Shaper bends it through a curve.");
            c (op (i, oWave), p + "wave", n + "Wave", MD_WAVES, 0, "The operator's own waveform. Noise ignores pitch; Pitched Noise follows it.");
            f (op (i, oBend), p + "bend", n + "Bend", 0, 1, 0, U_PCT, "Squeezes the first half of the wave. Adds harmonics to a sine and works as pulse width on a square.");
            f (op (i, oCoarse), p + "crs", n + "Ratio", 0, 32, 1, U_RATIO, "Frequency compared with the played note. Whole numbers stay in tune. The first position is one octave down.");
            f (op (i, oFine), p + "fin", n + "Fine Ratio", 0, 1, 0, U_X, "Slides the ratio up towards double. Odd values give bells and metal.");
            f (op (i, oDet), p + "det", n + "Detune", -50, 50, 0, U_CENT, "Detune in cents. A few cents make operators beat slowly against each other.");
            c (op (i, oFixed), p + "fix", n + "Fixed", "Ratio|Fixed", 0, "Fixed keeps the same frequency on every key. Good for drums, formants and slow movement.");
            f (op (i, oHz), p + "hz", n + "Fixed Hz", 0, 1, .7f, U_FHZ, "Frequency when set to Fixed, 0.1 Hz to 10 kHz.");
            f (op (i, oLevel), p + "lev", n + "Level", 0, 1, i == 0 ? .85f : .5f, U_PCT, "How strong this operator is: loudness when it goes to the output, modulation depth when it feeds another operator.");
            f (op (i, oOut), p + "out", n + "To Output", 0, 1, i == 0 ? 1.f : 0.f, U_PCT, "How much of this operator you hear directly. An operator can feed others and be heard at the same time.");
            f (op (i, oPan), p + "pan", n + "Pan", -1, 1, 0, U_PAN, "Stereo position of this operator's direct output.");
            f (op (i, oA), p + "ma", n + "Tone A", 0, 1, .5f, U_PCT, "First tone control of the chosen mode: ring depth, filter cutoff, fold gain, comb ring time, crush rate, drive amount or phaser position. In FM it sets how deep the incoming modulation bites.");
            f (op (i, oB), p + "mb", n + "Tone B", 0, 1, .3f, U_PCT, "Second tone control of the chosen mode: ring shape, filter resonance, fold offset, comb brightness, crush bits, drive low end or phaser feedback. In FM it smooths the incoming modulation.");
            f (op (i, oMix), p + "mx", n + "Own Wave", 0, 1, 1, U_PCT, "How much of the operator's own wave goes into the shaping. Turn it down to process only what is patched in. Not used by FM and Ring.");
            f (op (i, oVel), p + "vel", n + "Velocity", 0, 1, .3f, U_PCT, "How much playing harder raises this operator. On a modulator it makes hard notes brighter.");
            f (op (i, oKey), p + "key", n + "Key Scale", -1, 1, 0, U_BI, "Level change over the keyboard. Negative values calm high notes down, which keeps FM smooth up there.");
            f (op (i, oDly), p + "ed", n + "Env Delay", 0, 1, 0, U_TIME, "Wait before the envelope starts.");
            f (op (i, oAtt), p + "ea", n + "Env Attack", 0, 1, 0, U_TIME, "Rise time. Never faster than 1 ms, so notes do not click.");
            f (op (i, oDec), p + "ec", n + "Env Decay", 0, 1, .55f, U_TIME, "Time from the peak down to the break level.");
            f (op (i, oBrk), p + "eb", n + "Env Break", 0, 1, 1, U_PCT, "Level between the two decay stages. A fast drop to the break and a slow slope after it is the classic electric piano shape.");
            f (op (i, oSlp), p + "el", n + "Env Slope", 0, 1, .7f, U_TIME, "Time from the break level to the sustain level.");
            f (op (i, oSus), p + "es", n + "Env Sustain", 0, 1, 1, U_PCT, "Level while the key is held.");
            f (op (i, oRel), p + "er", n + "Env Release", 0, 1, .4f, U_TIME, "Fade after the key is let go.");
            f (op (i, oCrv), p + "ev", n + "Env Curve", 0, 1, .5f, U_PCT, "Shape of the falls. Left is a straight line, right drops quickly and tails off.");
            c (op (i, oLoop), p + "eo", n + "Env Loop", OO, 0, "Repeats attack and decay while the key is held, like an extra LFO shaped by the envelope.");
        }
        for (int i = 0; i < OPS; ++i) for (int j = 0; j < OPS; ++j)
        {
            const std::string a = std::to_string (i + 1), b = std::to_string (j + 1);
            if (i == j) f (route (i, j), "r" + a + b, "Op " + a + " Feedback", 0, 1, 0, U_PCT, "The operator feeding itself. A little adds edge, a lot turns a sine into a saw and then noise.");
            else f (route (i, j), "r" + a + b, "Op " + a + " to Op " + b, 0, 1, i == 1 && j == 0 ? 1.f : 0.f, U_PCT, "Cable from operator " + a + " into operator " + b + ". Loops are allowed.");
        }
        c (P_VMODE, "vmode", "Voice Mode", "Poly|Mono|Legato", 0, "Poly plays chords. Mono restarts the envelopes on each note, Legato does not when notes overlap.");
        c (P_POLY, "poly", "Polyphony", "8|16|32|64|128|256|512", 4, "The most voices at once. Voices only cost something while they sound; unison uses several per note. If the computer cannot keep up, the oldest fading notes go first."); 
        f (P_UNI, "uni", "Unison", 1, 32, 1, U_INT, "Stacked copies of each note.");
        f (P_UDET, "udet", "Unison Detune", 0, 1, .25f, U_PCT, "How far apart the copies are tuned.");
        f (P_USPR, "uspr", "Unison Spread", 0, 1, .7f, U_PCT, "How wide the copies sit in stereo.");
        f (P_GLIDE, "glide", "Glide", 0, 1, 0, U_TIME, "Slide time between notes. Zero is off.");
        c (P_GLEG, "gleg", "Glide When", "Always|Overlap", 0, "Glide on every note, or only when notes overlap.");
        f (P_DRIFT, "drift", "Drift", 0, 1, .15f, U_PCT, "Makes every note a little different, like old analog gear: tuning, envelope times, operator levels, wave shape, cutoff and loudness all wander a bit.");
        f (P_BEND, "bend", "Bend Range", 0, 24, 2, U_INT, "Pitch bend range in semitones.");
        f (P_OCT, "oct", "Octave", -3, 3, 0, U_INT, "Shifts the whole sound by octaves.");
        c (P_PHASE, "phase", "Phase", "Restart|Random|Free", 0, "Restart makes every note start the same, best for punch. Random and Free sound more alive.");
        f (P_VEL, "vel", "Velocity", 0, 1, .5f, U_PCT, "How much playing harder raises the volume.");
        f (P_FMAMT, "fmamt", "FM Amount", 0, 2, 1, U_PCT, "Scales every cable between operators at once. The quickest way from soft to wild.");
        f (P_GATK, "gatk", "Attack All", -1, 1, 0, U_BI, "Moves the attack of every operator at once.");
        f (P_GDEC, "gdec", "Decay All", -1, 1, 0, U_BI, "Moves the decay and release of every operator at once. The fastest way from pluck to pad.");
        f (P_VOL, "vol", "Volume", 0, 1, .7f, U_PCT, "Level of the sound going into the effects. For the final loudness use Master Out beside the meter.");
        f (P_TRIM, "trim", "Sound Trim", -24, 24, 0, U_DB, "Level match of this sound."); 
        f (P_TUNE, "tune", "Master Tune", -100, 100, 0, U_CENT, "Tunes the whole synth in cents.");
        c (P_QUAL, "qual", "Quality", "Normal 2x|High 4x", 0, "Internal oversampling. High keeps extreme FM cleaner and uses about twice the CPU."); v[P_QUAL].autom = false;
        c (P_FON, "fon", "Filter On", OO, 0, "Switches the voice filter on or off.");
        c (P_FTYPE, "ftype", "Filter Type", "Low 12|Low 24|Ladder|Growl|Band|High 12|High 24|Notch|Peak|Diode 18|Vowel", 1, "Ladder is round and creamy. Growl bites and screams when resonance is high. Diode 18 is the squelchy acid one. Vowel talks: its cutoff goes from OO through OH, AH and EH to EE.");
        f (P_FCUT, "fcut", "Cutoff", 0, 1, .7f, U_CUT, "Filter frequency. Drag the curve too.");
        f (P_FRES, "fres", "Resonance", 0, 1, .15f, U_PCT, "Boost at the cutoff.");
        f (P_FDRV, "fdrv", "Filter Drive", 0, 1, 0, U_PCT, "Warm saturation going into the filter, level matched.");
        f (P_FENV, "fenv", "Env to Cutoff", -1, 1, 0, U_BI, "How far the filter envelope moves the cutoff.");
        f (P_FKEY, "fkey", "Key to Cutoff", 0, 1, .3f, U_PCT, "At 100% the cutoff follows the keyboard exactly.");
        f (P_FVEL, "fvel", "Velocity to Cutoff", 0, 1, 0, U_PCT, "Harder notes open the filter more.");
        const char* en[3] = { "Filter", "Pitch", "Mod" };
        for (int e = 0; e < 3; ++e)
        {
            const std::string p = "g" + std::to_string (e + 1), n = std::string (en[e]) + " Env ";
            f (eg (e, eA), p + "a", n + "Attack", 0, 1, 0, U_TIME, "Rise time.");
            f (eg (e, eD), p + "d", n + "Decay", 0, 1, .5f, U_TIME, "Fall time to the sustain level.");
            f (eg (e, eS), p + "s", n + "Sustain", 0, 1, e == 1 ? 0.f : .3f, U_PCT, "Level while the key is held.");
            f (eg (e, eR), p + "r", n + "Release", 0, 1, .45f, U_TIME, "Fade after the key is let go.");
            c (eg (e, eLoop), p + "l", n + "Loop", OO, 0, "Repeats attack and decay while the key is held.");
        }
        f (P_PENV, "penv", "Env to Pitch", -48, 48, 0, U_SEMI, "How far the pitch envelope bends the note, in semitones. Short and large makes kicks, zaps and hoover starts.");
        for (int l = 0; l < 3; ++l)
        {
            const std::string p = "l" + std::to_string (l + 1), n = "LFO " + std::to_string (l + 1) + " ";
            c (lfo (l, lShape), p + "sh", n + "Shape", "Sine|Triangle|Saw Up|Saw Down|Square|Steps|Drift|Claw", 0, "Steps jumps to random values, Drift glides between them, Claw is a sharp hit that fades.");
            f (lfo (l, lRate), p + "rt", n + "Rate", 0, 1, .76f, U_LFO, "Speed, 0.02 to 30 Hz.");
            c (lfo (l, lSync), p + "sy", n + "Sync", "Free|Tempo", 0, "Follow the song tempo.");
            c (lfo (l, lDiv), p + "dv", n + "Division", MD_DIVS, 4, "Length of one cycle in tempo mode.");
            c (lfo (l, lMode), p + "md", n + "Start", "Free|Key|Once", l == 0 ? 0 : 1, "Free runs all the time, Key restarts with each note, Once plays a single cycle.");
            f (lfo (l, lFade), p + "fd", n + "Fade In", 0, 1, 0, U_TIME, "Brings the LFO in slowly after each note.");
        }
        f (P_L1P, "l1p", "LFO 1 to Pitch", 0, 1, 0, U_PCT, "Vibrato depth from LFO 1. The mod wheel adds to it.");
        f (P_L2C, "l2c", "LFO 2 to Cutoff", -1, 1, 0, U_BI, "Filter movement from LFO 2.");
        for (int m = 0; m < 4; ++m) f (P_MACRO + m, "mac" + std::to_string (m + 1), "Macro " + std::to_string (m + 1), 0, 1, 0, U_PCT, "On the factory sounds: 1 is bite, 2 is length, 3 is colour, 4 is space. Choose what it moves on the MATRIX page, then automate it from your DAW.");
        for (int s = 0; s < SLOTS; ++s)
        {
            const std::string p = "m" + std::to_string (s + 1), n = "Mod " + std::to_string (s + 1) + " ";
            c (mat (s, 0), p + "s", n + "Source", MD_SRCS, 0, "What does the moving.");
            c (mat (s, 1), p + "v", n + "Via", MD_SRCS, 0, "Optional second source that scales the first, for example LFO 1 via Mod Wheel.");
            c (mat (s, 2), p + "d", n + "Target", MD_DSTS, 0, "What gets moved.");
            f (mat (s, 3), p + "a", n + "Amount", -1, 1, 0, U_BI, "Depth and direction.");
        }
        c (P_ARP, "arp", "Arp", OO, 0, "Plays held notes one at a time. With the sequencer on it follows the sequencer's rhythm.");
        c (P_AMODE, "amode", "Arp Order", "Up|Down|Up Down|As Played|Random|Converge", 0, "Order of the notes.");
        f (P_AOCT, "aoct", "Arp Octaves", 1, 4, 1, U_INT, "How many octaves the pattern climbs.");
        c (P_ARATE, "arate", "Step Rate", MD_DIVS, 8, "Step length for the arp and the sequencer.");
        f (P_AGATE, "agate", "Gate", .05f, 1, .6f, U_PCT, "Note length inside a step. 100% ties into the next note.");
        f (P_SWING, "swing", "Swing", 0, 1, 0, U_PCT, "Moves every second step later.");
        c (P_LATCH, "latch", "Latch", OO, 0, "Keeps playing after you let go of the keys.");
        c (P_SEQ, "seq", "Sequencer", OO, 0, "Plays the pattern on whatever you hold, so chords work too.");
        f (P_SLEN, "slen", "Steps", 1, 16, 16, U_INT, "Pattern length.");
        c (P_SMODE, "smode", "Direction", "Forward|Backward|Bounce|Outside In|Random", 0, "The order the steps are played in.");
        for (int l = 0; l < LANES; ++l) f (P_LSMOOTH + l, "ls" + std::to_string (l + 1), "Lane " + std::to_string (l + 1) + " Smooth", 0, 1, .15f, U_PCT, "Glides the motion lane between steps. Zero jumps, without clicks.");
        for (int s = 0; s < STEPS; ++s)
        {
            const std::string p = "s" + std::to_string (s + 1), n = "Step " + std::to_string (s + 1) + " ";
            c (step (s, 0), p + "o", n + "On", OO, 1, "Plays or skips this step.");
            f (step (s, 1), p + "p", n + "Pitch", -24, 24, 0, U_SEMI, "Pitch of this step compared with the held keys.");
            f (step (s, 2), p + "v", n + "Velocity", 0, 1, .8f, U_PCT, "Loudness of this step."); v[(size_t) step (s, 1)].integer = true;
            for (int k = 1; k <= MORE; ++k) { f (stepNote (s, k), p + "n" + std::to_string (k + 1), n + "Note " + std::to_string (k + 1), NOFF, 24, NOFF, U_SEMI, "Extra note of this step, for chords. The lowest position is off."); v[(size_t) stepNote (s, k)].integer = true; }
            f (stepStart (s), p + "t", n + "Start", 0, .9f, 0, U_PCT, "Starts this step later, as a share of the step. Good for a lazy or flammed feel.");
            f (step (s, 3), p + "g", n + "Length", .1f, 2, 1, U_X, "Note length of this step, multiplied with Gate.");
        }
        for (int l = 0; l < LANES; ++l) for (int s = 0; s < STEPS; ++s) f (lane (l, s), "n" + std::to_string (l + 1) + "_" + std::to_string (s + 1), "Lane " + std::to_string (l + 1) + " Step " + std::to_string (s + 1), 0, 1, 0, U_PCT, "Motion value. Use Lane " + std::to_string (l + 1) + " as a source on the MATRIX page.");
        f (fx (xDrive), "xdrive", "Drive", 0, 1, 0, U_PCT, "Smooth tube-like saturation, level matched.");
        f (fx (xTrans), "xtrans", "Transistor", 0, 1, 0, U_PCT, "Heavier, slightly lopsided saturation with more low end weight.");
        f (fx (xFuzz), "xfuzz", "Fuzz", 0, 1, 0, U_PCT, "Dirty and loud. Above 50% it gets nasty on purpose.");
        f (fx (xDrvMix), "xdmix", "Drive Mix", 0, 1, 1, U_PCT, "Blend of driven and clean sound.");
        f (fx (xChoRate), "xcrate", "Motion A Rate", 0, 1, .35f, U_PCT, "Speed of the effect in slot A.");
        f (fx (xChoDepth), "xcdep", "Motion A Depth", 0, 1, .5f, U_PCT, "How far the effect in slot A moves.");
        f (fx (xChoMix), "xcmix", "Motion A Mix", 0, 1, 0, U_PCT, "Amount of the effect in slot A. Zero is off.");
        c (fx (xDlyType), "xdtype", "Delay Type", "Studio|Tape|Pong|Mod|Reverse", 2, "Character of the echoes.");
        c (fx (xDlyDiv), "xddiv", "Delay Time", "1/16|1/8|1/8.|1/4|1/4.|1/2|1 bar|2 bars|4 bars", 2, "Echo time, locked to the tempo.");
        f (fx (xDlyFb), "xdfb", "Delay Repeat", 0, 1, .35f, U_PCT, "How many echoes follow.");
        f (fx (xDlyTone), "xdtone", "Delay Tone", 0, 1, .6f, U_PCT, "Darkens the echoes so they sit behind.");
        f (fx (xDlyWide), "xdwide", "Delay Width", 0, 1, 0, U_PCT, "Moves the right echo a little later.");
        f (fx (xDlyMod), "xdmod", "Delay Mod", 0, 1, 0, U_PCT, "Wow and movement in the echoes.");
        f (fx (xDlyDuck), "xdduck", "Delay Duck", 0, 1, 0, U_PCT, "Echoes dip while you play and come back in the gaps.");
        f (fx (xDlyShim), "xdshim", "Delay Shimmer", 0, 1, 0, U_PCT, "Feeds a pitch shifted copy back into the echoes.");
        f (fx (xDlyShift), "xdshift", "Shimmer Pitch", -12, 12, 12, U_SEMI, "Pitch of the shimmer copy."); v[(size_t) fx (xDlyShift)].integer = true;
        f (fx (xDlyMix), "xdlmix", "Delay Mix", 0, 1, 0, U_PCT, "Amount of delay. Zero is off.");
        c (fx (xRevType), "xrtype", "Reverb Type", "Plate|Hall|Velvet|Room|Chamber|Arena|Spring|Gated|Reverse", 1, "The kind of space.");
        f (fx (xRevSize), "xrsize", "Reverb Size", .3f, 1.5f, 1, U_X, "Size of the space.");
        f (fx (xRevDecay), "xrdec", "Reverb Decay", 0, 1, .55f, U_PCT, "How long the tail rings.");
        f (fx (xRevDamp), "xrdamp", "Reverb Damp", .5f, 1, .82f, U_CUT, "Highs above this fade first.");
        f (fx (xRevPre), "xrpre", "Pre Delay", 0, 200, 15, U_MS, "Gap before the reverb, keeps the hit clear.");
        f (fx (xRevMod), "xrmod", "Reverb Mod", 0, 1, .4f, U_PCT, "Slow movement in the tail.");
        f (fx (xRevShim), "xrshim", "Shimmer Voice 1", 0, 1, 1, U_PCT, "How loud the first shimmer voice is. Shimmer Wet turns the whole shimmer up.");
        f (fx (xRevHp), "xrhp", "Reverb Low Cut", 0, .6f, .35f, U_CUT, "Keeps the reverb out of the bass.");
        f (fx (xRevLp), "xrlp", "Reverb High Cut", .5f, 1, .9f, U_CUT, "Softens the top of the reverb.");
        f (fx (xRevMix), "xrmix", "Reverb Wet", 0, 1, 0, U_PCT, "How much of the chosen reverb you hear. Zero is off.");
        f (fx (xOpPr), "xopr", "Opto Squeeze", 0, 100, 30, U_INT, "How hard the slow, smooth leveller works.");
        f (fx (xOpGn), "xogn", "Opto Gain", 0, 100, 50, U_INT, "Level after the leveller. 50 is neutral.");
        f (fx (xOpMix), "xomix", "Opto Mix", 0, 1, 0, U_PCT, "Amount of levelling. Zero is off.");
        f (fx (xOtt), "xott", "Upward Squeeze", 0, 1, 0, U_PCT, "Three band squeeze that lifts quiet detail. Big, bright and modern.");
        f (fx (xDmAmt), "xdmamt", "Multiband Amount", 0, 1, .5f, U_PCT, "How hard all four bands are squeezed at once: 0% leaves the sound alone, 50% is the bands as set, more digs deeper. With Makeup up, more is louder and denser.");
        f (fx (xDmMix), "xdmmix", "Multiband Mix", 0, 1, 0, U_PCT, "Blend of the clean sound (left) and the squeezed one (right). Zero is off.");
        const char* MT = "Ensemble|Chorus|Flanger|Phaser|Tremolo|Pan|Rotary|Vibrato|Detune"; const char* mtip = "Which effect this slot runs. Ensemble is our four-tap string machine chorus, the rest come from Purrrverb.";
        for (int k = 0; k < 2; ++k)
        {
            const std::string p = k ? "xb" : "xa", n = k ? "Motion B " : "Motion A "; c (fx (k ? xMTyB : xMTyA), p + "type", n + "Type", MT, k ? 3 : 0, mtip);
            if (k) { f (fx (xMRtB), p + "rate", n + "Rate", 0, 1, .3f, U_PCT, "Speed of the effect in slot B."); f (fx (xMDpB), p + "dep", n + "Depth", 0, 1, .5f, U_PCT, "How far the effect in slot B moves."); f (fx (xMMxB), p + "mix", n + "Mix", 0, 1, 0, U_PCT, "Amount of the effect in slot B. Zero is off."); }
            f (fx (k ? xMFbB : xMFbA), p + "fb", n + "Feedback", -1, 1, 0, U_BI, "Feeds the effect back into itself. Sharpens flangers and phasers.");
            f (fx (k ? xMWdB : xMWdA), p + "wid", n + "Width", 0, 1, .7f, U_PCT, "Stereo width of the movement.");
            f (fx (k ? xMNoB : xMNoA), p + "num", n + "Voices", 1, 7, 3, U_INT, "Voices for Chorus and Detune, notches for the Phaser (1 to 2: four stages, 3 to 5: eight, 6 to 7: twelve).");
        }
        c (fx (xDlySync), "xdsync", "Delay Clock", "Tempo|Free", 0, "Tempo uses note lengths, Free uses milliseconds.");
        f (fx (xDlyMs), "xdms", "Delay Free Time", 1, 2000, 350, U_MS, "Echo time in Free mode.");
        c (fx (xDlyClr), "xdclr", "Clear Echoes", "Never|New note|Beat|Bar|2 bars|4 bars", 0, "Wipes old echoes on a new note or on the grid, for tidy or gated delays.");
        f (fx (xRevColor), "xrcol", "Reverb Color", -1, 1, 0, U_BI, "Dark to bright tilt of the Velvet type.");
        f (fx (xRevLevel), "xrlev", "Reverb Level", 0, 2, 1, U_PCT, "Loudness of the reverb alone.");
        f (fx (xRevSt), "xrsh1", "Shimmer Pitch", -12, 24, 12, U_SEMI, "Pitch of the first shimmer voice."); f (fx (xRevShim2), "xrshim2", "Shimmer Voice 2", 0, 1, 0, U_PCT, "How loud the second shimmer voice is. Try it a fifth above."); f (fx (xRevSt2), "xrsh2", "Shimmer 2 Pitch", -12, 24, 7, U_SEMI, "Pitch of the second shimmer voice. A fifth above the first sounds huge.");
        v[(size_t) fx (xRevSt)].integer = v[(size_t) fx (xRevSt2)].integer = true;
        f (fx (xRevSpec), "xrspec", "Reverb Shape", 0, 1, .5f, U_PCT, "Spring: tension. Gated: how long the gate stays open. Reverse: length of the backwards swell.");
        f (fx (xLexMix), "xlmix", "Lexicat Blend (old)", 0, 1, 0, U_PCT, "Kept so that automation from older projects still works. Use Lexicat Wet."); c (fx (xLexMode), "xlmode", "Lexicat Mode", "Hall|Random Hall|Plate|Chamber|Room", 0, "Lexicat's own rooms.");
        f (fx (xLexBass), "xlbass", "Lexicat Bass", .2f, 2, 1, U_X, "Low end decay compared with the mids."); f (fx (xLexX), "xlx", "Lexicat Crossover", .2f, .7f, .466f, U_CUT, "Where bass ends and mids begin."); f (fx (xLexShape), "xlshape", "Lexicat Shape", 0, 1, .5f, U_PCT, "How the start of the tail builds up."); f (fx (xLexSpread), "xlspr", "Lexicat Spread", 0, 1, .5f, U_PCT, "How long that build-up lasts."); f (fx (xLexDiff), "xldiff", "Lexicat Diffusion", 0, 1, .7f, U_PCT, "Grainy to smooth."); f (fx (xLexSpin), "xlspin", "Lexicat Spin", 0, 1, .5f, U_PCT, "Speed of the movement in the tail."); f (fx (xLexWander), "xlwan", "Lexicat Wander", 0, 1, .5f, U_PCT, "Depth of the movement in the tail."); f (fx (xLexEarly), "xlear", "Lexicat Early", 0, 1, .5f, U_PCT, "Level of the first reflections.");
        c (fx (xOpMode), "xomode", "Opto Mode", "Compress|Limit", 0, "Compress is gentle (about 3:1), Limit is firm (about 10:1).");
        f (fx (xMbX1), "xmx1", "Multiband Split 1", .1f, .45f, .2507f, U_CUT, "Border between low and low mid."); f (fx (xMbX2), "xmx2", "Multiband Split 2", .45f, .72f, .6123f, U_CUT, "Border between low mid and high mid."); f (fx (xMbX3), "xmx3", "Multiband Split 3", .72f, .97f, .87f, U_CUT, "Border between high mid and high.");
        f (fx (xMbAtk), "xmatk", "Multiband Attack", .1f, 4, 1, U_X, "Makes all four attack times shorter or longer. More lets the hits through."); f (fx (xMbRel), "xmrel", "Multiband Release", .1f, 4, 1, U_X, "Makes all four release times shorter or longer.");
        { const char* bn[4] = { "Low", "Low Mid", "High Mid", "High" }; const float ra[4] = { .79f, .78f, .65f, .83f }; for (int b = 0; b < 4; ++b) { const std::string p = "xm" + std::to_string (b + 1), n = std::string ("MB ") + bn[b] + " "; f (mbp (b, 0), p + "t", n + "Threshold", -48, 0, -20, U_DB, "Above this level the band gets squeezed. Drag the line in the display too."); f (mbp (b, 1), p + "r", n + "Squeeze", 0, 1, ra[b], U_PCT, "How firmly the band is held. 50% is 2:1, 75% is 4:1, 100% stops it dead."); f (mbp (b, 2), p + "g", n + "Gain", -12, 12, 0, U_DB, "Level of the band after the squeeze."); f (mbp (b, 3), p + "l", n + "Limit", -24, 0, 0, U_DB, "The band's own limiter: nothing in this band gets louder than this."); } }
        f (fx (xLimPush), "xlpush", "Limiter Push", 0, 18, 0, U_DB, "Drives the sound into the final limiter for loudness."); f (fx (xLimCeil), "xlceil", "Limiter Ceiling", -6, -.3f, -.3f, U_DB, "The loudest peak that can leave the synth.");
        const float efr[EQB] = { .2f, .42f, .67f, .87f, .08f, .55f, .77f, .95f }; const int ety[EQB] = { 1, 0, 0, 2, 3, 0, 0, 4 };
        for (int b = 0; b < EQB; ++b)
        {
            const std::string p = "q" + std::to_string (b + 1), n = "EQ " + std::to_string (b + 1) + " ";
            c (eqp (b, qOn), p + "on", n + "On", OO, 0, "Switches this EQ band on or off."); c (eqp (b, qTy), p + "ty", n + "Type", "Peak|Low Shelf|High Shelf|Low Cut|High Cut|Notch|Formant", ety[b], "Shape of the band. Formant is two linked peaks, like a vowel.");
            f (eqp (b, qF), p + "f", n + "Freq", 0, 1, efr[b], U_CUT, "Centre of the band. Drag the dot on the curve."); f (eqp (b, qG), p + "g", n + "Gain", -18, 18, 0, U_DB, "Boost or cut."); f (eqp (b, qQ), p + "q", n + "Q", .2f, 12, 1, U_NUM, "Low is wide, high is narrow.");
            c (eqp (b, qDy), p + "dy", n + "Dynamic", OO, 0, "The band moves from Gain to Dyn Gain when its own frequencies get loud. Tames harsh notes only when they happen. Works on peaks, shelves and formants."); f (eqp (b, qTh), p + "th", n + "Threshold", -60, 0, -24, U_DB, "Level where the dynamic part starts."); f (eqp (b, qDg), p + "dg", n + "Dyn Gain", -18, 18, -6, U_DB, "Gain the band moves to when it gets loud.");
            c (eqp (b, qSa), p + "sa", n + "Saturation", "Off|Tape|Tube|Transistor|Hard|Soft|Fat Cat", 0, "Adds colour only to what this band lets through. The level stays the same."); f (eqp (b, qAm), p + "am", n + "Sat Amount", 0, 1, .3f, U_PCT, "How hot the band's saturation runs.");
        }
        const char* tyT = "The flavour of the mode: low, high, band or notch for the filters, normal or hollow for Comb, bits or 1-bit for Crush (1-bit steps up or down like the sample channel of an 8-bit console), warm or hard for Drive, peak or shelf for EQ, four curves for Shaper.";
        for (int i = 0; i < OPS; ++i)
        {
            const std::string p = "o" + std::to_string (i + 1), n = "Op " + std::to_string (i + 1) + " ";
            c (ox (i, oxTy), p + "ty", n + "Flavour", "A|B|C|D", 0, tyT);
            f (ox (i, oxKN), p + "kn", n + "Key Centre", 0, 127, 60, U_NOTE, "The key where Key Left and Key Right do nothing. Away from it they take over."); v[(size_t) ox (i, oxKN)].integer = true;
            f (ox (i, oxKL), p + "kl", n + "Key Left", -1, 1, 0, U_KS, "Level change below the centre key, in dB per octave. Up to 24 dB either way.");
            f (ox (i, oxKH), p + "kh", n + "Key Right", -1, 1, 0, U_KS, "Level change above the centre key, in dB per octave. Negative values keep high notes soft.");
            f (ox (i, oxRK), p + "rk", n + "Env Key", 0, 1, .25f, U_PCT, "How much faster the envelope runs on higher keys, like the strings of a piano. At 100% it is twice as fast per octave.");
            c (ox (i, oxEG), p + "et", n + "Env Type", "Smooth|Decibel", 0, "Smooth uses the Curve knob. Decibel falls evenly in dB and reacts to velocity like the classic digital synths; imported DX sounds use it.");
        }
        f (P_TRANS, "trans", "Transpose", -24, 24, 0, U_SEMI, "Shifts the whole sound in semitones."); v[P_TRANS].integer = true;
        c (P_FBR, "fbr", "Feedback Range", "Normal|Wide", 0, "Wide lets feedback go two and a half times further, into full noise.");
        c (P_SCALE, "scale", "Tuning", "Equal|Just|Pythagorean|Meantone|Werckmeister|Kirnberger|Rast|Your own", 0, "How the twelve notes are tuned. Equal is normal tuning. The others make chords purer in some keys.");
        c (P_SROOT, "sroot", "Tuning Root", "C|C#|D|D#|E|F|F#|G|G#|A|A#|B", 0, "The key the tuning is built on.");
        for (int k = 0; k < 12; ++k) f (P_SCT + k, "sc" + std::to_string (k + 1), "Tuning Degree " + std::to_string (k + 1), -100, 100, 0, U_CENT, "Your own tuning: cents away from normal for this step above the root.");
        f (P_MOUT, "mout", "Master Out", -60, 12, 0, U_DB, "The very last volume, after all effects. It never changes the tone. Double click for 0 dB."); v[P_MOUT].def = 0;
        c (P_MPE, "mpe", "MPE", "Auto|Off|24|48|96", 0, "For keyboards where every finger bends its own note. Auto notices such a keyboard by itself and uses the usual range of 48. Pick a number if your controller uses another range. Slide and Aftertouch on the MATRIX page then follow each finger.");
        f (P_DHP, "dlhp", "Delay Low Cut", 0, .7f, 0, U_CUT, "Keeps the echoes out of the bass, so kick and bass stay clear. All the way down is off."); f (P_DLP, "dllp", "Delay High Cut", .45f, 1, 1, U_CUT, "Takes the top off the echoes so they sit behind. All the way up is off. Tone darkens each repeat more, this one cuts them all alike.");
        c (P_DSL, "dlsl", "Delay Cut Slope", "6 dB|12 dB|24 dB", 1, "How steep the two cuts of the delay are, per octave. 24 dB is a clean wall."); c (P_RSL, "rvsl", "Reverb Cut Slope", "6 dB|12 dB|24 dB", 0, "How steep the two cuts of the reverb are, per octave. 24 dB is a clean wall.");
        f (P_SHW, "shwet", "Shimmer Wet", 0, 1, 0, U_PCT, "How much of the tail climbs in octaves. Zero is off. It glows inside the reverb and Lexicat, so one of them has to be up."); f (P_LXW, "lxwet", "Lexicat Wet", 0, 1, 0, U_PCT, "How much of Lexicat you hear. Zero is off. It plays alone or together with the reverb.");
        f (P_DMK, "xdmmk", "Multiband Makeup", 0, 1, 1, U_PCT, "Gives back the level that was squeezed away, like the autogain of MultiPaw. At 100% more Amount is fuller and louder, lower keeps it at the same volume.");
        f (P_DMO, "xdmout", "Multiband Output", -24, 12, 0, U_DB, "Level after the multiband. Use it to compare squeezed and clean at the same volume.");
        c (P_PLAY, "play", "Play Melody", OO, 0, "Plays the chosen melody. It can be automated, and follows the song position while your DAW is playing.");
        { std::string m; for (int k = 0; k < 24; ++k) m += (k < (int) riffs().size() ? std::string (riffs()[(size_t) k].name) : "Spare " + std::to_string (k + 1)) + "|"; for (int k = 1; k <= 8; ++k) m += "Mine " + std::to_string (k) + (k < 8 ? "|" : ""); c (P_MEL, "melody", "Melody", m.c_str(), 0, "Which melody the Play button uses."); }
        { std::string m = "None"; for (int k = 1; k <= 16; ++k) m += "|Scene " + std::to_string (k); c (P_SCENE, "scene", "Scene", m.c_str(), 0, "Switches to one of the sixteen sounds you stored on the SOUNDS page. Automate this one to change sounds in the middle of a song."); }
        f (P_ACC, "accent", "Accent", 0, 1, .7f, U_PCT, "How hard accented steps hit: louder, brighter, more resonance and a shorter filter envelope.");
        for (int s = 0; s < STEPS; ++s) { c (P_SACC + s, "acc" + std::to_string (s + 1), "Step " + std::to_string (s + 1) + " Accent", OO, 0, "Accent: this step hits harder and squeals more."); c (P_SSLD + s, "sld" + std::to_string (s + 1), "Step " + std::to_string (s + 1) + " Slide", OO, 0, "Slide: this step ties into the next one and the pitch slides over, without a new attack."); }
        c (P_SAFE, "safe", "Safety Limiter", OO, 1, "A clean limiter after Master Out. It does nothing until a peak would pass 0 dB, then it dips just enough and lets go smoothly.");
        { const char* bn[9] = { "Drive", "EQ", "Opto", "Motion A", "Motion B", "Delay", "Reverb", "Upward", "MultiPaw" }; for (int k = 0; k < 9; ++k) c (P_XON + k, "xon" + std::to_string (k + 1), std::string (bn[k]) + " On", OO, 1, "Switches this effect on or off without losing its settings."); }
        return v;
    }();
    return t;
}
inline int find (const std::string& id) { const auto& t = table(); for (int i = 0; i < NP; ++i) if (t[(size_t) i].id == id) return i; return -1; }
inline float clampP (int i, float v) { const auto& x = table()[(size_t) i]; if (! std::isfinite (v)) v = x.def; v = std::min (x.mx, std::max (x.mn, v)); return x.integer || (i < P_ROUTE && (i - P_OP) % OPN == oCoarse) ? std::round (v) : v; }
inline std::string fmtHz (float h) { char b[32]; if (h < 10) std::snprintf (b, 32, "%.2f Hz", h); else if (h < 1000) std::snprintf (b, 32, "%.0f Hz", h); else std::snprintf (b, 32, "%.2f kHz", h / 1000); return b; }
inline std::string format (int i, float v)
{
    const auto& x = table()[(size_t) i]; char b[40];
    if (! x.ch.empty()) return x.ch[(size_t) std::min ((int) x.ch.size() - 1, std::max (0, (int) std::lround (v)))];
    switch (x.unit)
    {
        case U_PCT: std::snprintf (b, 40, "%.0f%%", v * 100); break;
        case U_BI: std::snprintf (b, 40, "%+.0f%%", v * 100); break;
        case U_INT: std::snprintf (b, 40, "%.0f", v); break;
        case U_TIME: { const float s = envSec (v); if (v <= 0 && i == P_GLIDE) return "Off"; if (s < .1f) std::snprintf (b, 40, "%.1f ms", s * 1000); else if (s < 1) std::snprintf (b, 40, "%.0f ms", s * 1000); else std::snprintf (b, 40, "%.2f s", s); break; }
        case U_CUT: return fmtHz (cutHz (v));
        case U_FHZ: return fmtHz (fixHz (v));
        case U_LFO: return fmtHz (lfoHz (v));
        case U_HZ: return fmtHz (v);
        case U_CENT: std::snprintf (b, 40, "%+.1f ct", v); break;
        case U_SEMI: if (v < -24.5f && i >= P_XN && i < P_SST) return "Off"; std::snprintf (b, 40, "%+.0f st", v); break;
        case U_PAN: if (std::fabs (v) < .005f) return "C"; std::snprintf (b, 40, "%.0f%s", std::fabs (v) * 100, v < 0 ? "L" : "R"); break;
        case U_DB: std::snprintf (b, 40, "%+.1f dB", v); break;
        case U_MS: std::snprintf (b, 40, "%.0f ms", v); break;
        case U_NOTE: { static const char* nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; const int n = (int) std::lround (v); std::snprintf (b, 40, "%s%d", nn[n % 12], n / 12 - 1); break; }
        case U_KS: std::snprintf (b, 40, "%+.1f dB", v * 24); break;
        case U_RATIO: return v < .5f ? "0.5" : std::to_string ((int) std::lround (v));
        default: std::snprintf (b, 40, "%.2f", v);
    }
    return b;
}

// ---------- sounds as text: only what differs from the start values ----------
struct Patch   // kept on the heap: the factory list makes a hundred of these and plugin hosts have small stacks
{
    std::vector<float> mem; float* p; Patch() : mem ((size_t) NP), p (mem.data()) { init(); } Patch (const Patch& o) : mem (o.mem), p (mem.data()) {} Patch& operator= (const Patch& o) { mem = o.mem; p = mem.data(); return *this; }
    void init() { const auto& t = table(); for (int i = 0; i < NP; ++i) p[i] = t[(size_t) i].def; } };
inline bool isGlobal (int i) { return i == P_VOL || i == P_TUNE || i == P_POLY || i == P_QUAL || i == P_BEND || i == P_MOUT || i == P_SAFE || i == P_MPE || i == P_PLAY || i == P_MEL || i == P_SCENE; }   // belongs to the plugin, not to a sound
inline float pawThr (float t, float amt) { return std::min (0.f, std::max (-60.f, amt < .5f ? t * 2 * amt : t - 24 * (amt - .5f))); }   // Amount: 0 leaves the sound alone, 50% is the band as written
// Sounds from before the makeup knob. In use: keep the old makeup, and take off about what the fixed Mix adds. Not in use: ready as Trance Master 2 for when Mix goes up.
inline void oldPaw (float* p)
{
    float& a = p[fx (xDmAmt)]; const float m = p[fx (xDmMix)];
    if (m > .001f) { p[P_DMK] = .4f; if (a < .5f) a = .5f - .48f * (.5f - a); p[P_DMO] = -13 * m * (1 - m); return; }
    p[P_DMK] = 1; const float t[4] = { 0, -25, -24, -25 }, u[4] = { 0, .7826f, .6466f, .8261f }; const auto& d = table(); for (int b = 0; b < 4; ++b) for (int k = 0; k < 2; ++k) if (p[mbp (b, k)] != d[(size_t) mbp (b, k)].def) return;
    for (int b = 0; b < 4; ++b) { p[mbp (b, 0)] = t[b]; p[mbp (b, 1)] = u[b]; }
}
inline std::string toText (const float* p) { std::string s = "v=3 "; const auto& t = table(); char b[64]; for (int i = 0; i < NP; ++i) if (! isGlobal (i) && (i == P_SHW || i == P_DMK || std::fabs (p[i] - t[(size_t) i].def) > 1e-5f)) { std::snprintf (b, 64, "%s=%.5g ", t[(size_t) i].id.c_str(), p[i]); s += b; } return s; }
// Before v0.6.1 one mix fed a blend of reverb and Lexicat, and shimmer had no wet knob. The sound stays the same.
inline void oldReverb (float* p, bool newShim, bool hasV1)
{
    if (! newShim) { float& a = p[fx (xRevShim)]; float& b = p[fx (xRevShim2)]; if (! hasV1) a = 0; const float m = std::max (a, b); p[P_SHW] = m; if (m > 0) { a /= m; b /= m; } else a = 1; }
    float& bl = p[fx (xLexMix)]; if (bl > 0) { float& mx = p[fx (xRevMix)]; p[P_LXW] = clampP (P_LXW, p[P_LXW] + mx * bl); mx *= 1 - bl; bl = 0; }
}
// Before v0.6.2 unison voices were turned down more. The trim takes the difference, so older sounds keep their level.
inline void oldUnison (float* p) { const float u = std::min (8.f, p[P_UNI]); if (u > 1) p[P_TRIM] = clampP (P_TRIM, p[P_TRIM] - 5 * std::log10 (u)); }
inline void fromText (const std::string& s, float* p)   // unknown names and bad numbers are ignored
{
    const auto& t = table(); for (int i = 0; i < NP; ++i) if (! isGlobal (i)) p[i] = t[(size_t) i].def;
    size_t a = 0; bool ns = false, v1 = false, v2 = false, mk = false; while (a < s.size()) { size_t e = s.find_first_of (" \n\r\t", a); if (e == std::string::npos) e = s.size(); const size_t q = s.find ('=', a); if (q != std::string::npos && q < e) { const int i = find (s.substr (a, q - a)); v2 |= i < 0 && s.compare (a, q - a, "v") == 0; mk |= i == P_DMK; ns |= i == P_SHW; v1 |= i == fx (xRevShim); if (i >= 0 && ! isGlobal (i)) p[i] = clampP (i, (float) std::atof (s.substr (q + 1, e - q - 1).c_str())); } a = e + 1; }
    oldReverb (p, ns, v1); if (! v2) oldUnison (p); if (! mk) oldPaw (p);
}

// ---------- 40 routing templates of our own: "a>b" cables, "=ab" operators that are heard, "*a" feedback ----------
struct Algo { const char* name; const char* def; };
inline const std::vector<Algo>& algos()
{
    static const std::vector<Algo> a = {
        { "Two Piles", "2>1 4>3 6>5 =135 *6" }, { "Tall Tail", "6>5 5>4 4>3 3>2 2>1 =1 *6" }, { "Twin Towers", "3>2 2>1 6>5 5>4 =14 *6" }, { "Bunk Beds", "2>1 3>1 5>4 6>4 =14 *3 *6" },
        { "Six Pack", "=123456 *6" }, { "Paw Print", "2>1 3>1 4>1 5>1 =1 6>2 *6" }, { "Five Whiskers", "2>1 3>1 4>1 5>1 6>1 =1 *6" }, { "One Boss", "6>1 6>2 6>3 6>4 6>5 =12345 *6" },
        { "Cat Tree", "2>1 3>1 4>2 5>2 6>3 =1 *4" }, { "Zipper", "2>1 3>2 4>1 5>4 6>4 =1 *6" }, { "Chirp", "2>1 =13456 *2" }, { "Double Chirp", "2>1 4>3 =1356 *4" },
        { "Long and Short", "4>3 3>2 2>1 6>5 =15 *6" }, { "Tail and Kittens", "4>3 3>2 2>1 =156 *4" }, { "Stack Three Up", "3>2 2>1 =1456 *3" }, { "Shared Toy", "3>1 3>2 6>4 6>5 =1245 *3 *6" },
        { "Hourglass", "5>3 6>3 4>3 3>1 3>2 =12 *6" }, { "Diamond", "4>2 4>3 2>1 3>1 5>4 6>5 =1 *6" }, { "Two Diamonds", "3>1 3>2 6>4 6>5 1>4 =245 *6" }, { "Ladder Cat", "6>5 6>4 5>3 4>3 3>2 3>1 =12 *6" },
        { "Yarn Ball", "2>1 3>2 1>3 5>4 6>5 4>6 =14" }, { "Chase", "2>1 3>2 4>3 5>4 6>5 1>6 =1" }, { "Cross Paws", "2>1 1>2 4>3 3>4 6>5 5>6 =135" }, { "Mirror", "2>1 1>2 4>1 5>2 3>4 6>5 =12" },
        { "Wide Base", "4>1 5>2 6>3 =123 *4 *5 *6" }, { "Heavy Middle", "3>2 4>2 5>2 2>1 6>5 =1 *6" }, { "Top Hat", "6>5 5>1 5>2 5>3 5>4 =1234 *6" }, { "Fork", "4>3 3>1 3>2 5>1 6>2 =12 *4" },
        { "Ring Trio", "2>1 3>1 5>4 =146 *5" }, { "Lead Pair", "3>1 4>1 5>2 6>2 =12 *4 *6" }, { "Sub Purr", "3>2 4>3 5>4 =126 *5" }, { "Pounce", "6>1 5>1 4>5 3>4 =12 *6" },
        { "Nest", "6>4 6>5 5>4 4>2 4>3 =123 *6" }, { "Scratch", "2>1 3>1 3>2 4>2 4>3 5>4 6>4 =1 *6" }, { "Kick Drum", "2>1 4>3 =135 6>5 *4 *6" }, { "Bell Tree", "2>1 3>1 5>4 6>5 =14 *3" },
        { "Parallel Chain", "2>1 4>2 6>4 3>1 5>3 =1 *6 *5" }, { "Heard Chain", "6>5 5>4 4>3 3>2 2>1 =135 *6" }, { "All Together", "6>5 5>4 4>3 3>2 2>1 =123456" }, { "Purr Engine", "2>1 3>2 2>3 5>4 6>5 5>6 =14" },
        { "Plain", "=123456" }   // no cables, no feedback: six oscillators side by side
    };
    return a;
}
// Reads "2>1:80 =1:100 *6:25" style wiring. The number after the colon is the depth in percent; without it a cable is fully on.
inline bool routesFrom (const char* s, float* r36, float* out6)
{
    std::fill (r36, r36 + 36, 0.f); for (int i = 0; i < 6; ++i) out6[i] = 0; int n = 0;
    auto dg = [] (char c) { return c >= '1' && c <= '6' ? c - '1' : -1; };
    while (*s)
    {
        if (*s == ' ') { ++s; continue; } float* t[6]; int k = 0; float d = 1;
        if (*s == '=') { ++s; while (dg (*s) >= 0) { if (k < 6) t[k++] = out6 + dg (*s); ++s; } }
        else if (*s == '*') { const int a = dg (s[1]); if (a < 0) return false; t[k++] = r36 + a * 7; d = .25f; s += 2; }
        else { const int a = dg (*s); if (a < 0 || s[1] != '>') return false; const int b = dg (s[2]); if (b < 0) return false; t[k++] = r36 + a * 6 + b; s += 3; }
        if (*s == ':') { d = clampP (P_FMAMT, (float) std::atof (s + 1) / 100); d = std::min (1.f, d); ++s; while ((*s >= '0' && *s <= '9') || *s == '.') ++s; }
        if (*s && *s != ' ') return false; for (int i = 0; i < k; ++i) *t[i] = d; n += k;
    }
    return n > 0;
}
inline std::string routesTo (const float* p)   // the present wiring of a sound as text
{
    std::string s; char b[24]; auto put = [&] (float v, const char* fmt, int a, int c) { if (v <= .001f) return; char h[12]; std::snprintf (h, 12, fmt, a + 1, c + 1); std::snprintf (b, 24, "%s:%.4g ", h, v * 100); s += b; };
    for (int i = 0; i < 6; ++i) for (int j = 0; j < 6; ++j) if (i != j) put (p[route (i, j)], "%d>%d", i, j);
    for (int i = 0; i < 6; ++i) put (p[op (i, oOut)], "=%d", i, 0); for (int i = 0; i < 6; ++i) put (p[route (i, i)], "*%d", i, 0); if (! s.empty()) s.pop_back(); return s;
}
// The 32 classic six operator wirings plus eight more that FM players know by number. Used by the import and the algorithm browser.
inline const std::vector<const char*>& classicAlgos()
{
    static const std::vector<const char*> a = {
        "2>1 6>5 5>4 4>3 =13 *6", "2>1 6>5 5>4 4>3 =13 *2", "3>2 2>1 6>5 5>4 =14 *6", "3>2 2>1 6>5 5>4 4>6 =14", "2>1 4>3 6>5 =135 *6", "2>1 4>3 6>5 5>6 =135", "2>1 6>5 5>3 4>3 =13 *6", "2>1 6>5 5>3 4>3 =13 *4",
        "2>1 6>5 5>3 4>3 =13 *2", "3>2 2>1 5>4 6>4 =14 *3", "3>2 2>1 5>4 6>4 =14 *6", "2>1 4>3 5>3 6>3 =13 *2", "2>1 4>3 5>3 6>3 =13 *6", "2>1 5>4 6>4 4>3 =13 *6", "2>1 5>4 6>4 4>3 =13 *2", "2>1 4>3 3>1 6>5 5>1 =1 *6",
        "2>1 4>3 3>1 6>5 5>1 =1 *2", "2>1 3>1 6>5 5>4 4>1 =1 *3", "3>2 2>1 6>4 6>5 =145 *6", "3>1 3>2 5>4 6>4 =124 *3", "3>1 3>2 6>4 6>5 =1245 *3", "2>1 6>3 6>4 6>5 =1345 *6", "3>2 6>4 6>5 =1245 *6", "6>3 6>4 6>5 =12345 *6",
        "6>4 6>5 =12345 *6", "3>2 5>4 6>4 =124 *6", "3>2 5>4 6>4 =124 *3", "2>1 5>4 4>3 =136 *5", "4>3 6>5 =1235 *6", "5>4 4>3 =1236 *5", "6>5 =12345 *6", "=123456 *6",
        "4>3 3>2 5>2 6>2 2>1 =1 *6", "3>2 2>1 4>3 5>4 6>5 5>6 =1", "2>1 3>1 5>4 6>4 =14 *6", "3>1 4>1 5>1 6>1 3>2 4>2 5>2 6>2 =12 *6", "4>3 6>5 3>1 5>1 3>2 5>2 =12 *6", "3>1 4>1 3>2 4>2 6>5 =125 *6", "5>1 5>2 5>3 5>4 6>1 6>2 6>3 6>4 =1234 *6", "6>5 5>1 5>2 5>3 5>4 =1234 *6" };
    return a;
}
// The eight wirings of the classic four operator rack and keyboard synths (TX81Z, DX11, DX21, DX100). Operators 5 and 6 rest.
inline const std::vector<const char*>& rackAlgos()
{
    static const std::vector<const char*> a = { "4>3 3>2 2>1 =1 *4", "4>2 3>2 2>1 =1 *4", "3>2 2>1 4>1 =1 *4", "4>3 3>1 2>1 =1 *4", "2>1 4>3 =13 *4", "4>1 4>2 4>3 =123 *4", "4>3 =123 *4", "=1234 *4" };
    return a;
}
inline void algoRoutes (int n, float* r36, float* out6)   // cables on or off
{
    std::fill (r36, r36 + 36, 0.f);
    for (int i = 0; i < 6; ++i) out6[i] = 0;
    const char* s = algos()[(size_t) n].def;
    while (*s) { if (*s == ' ') { ++s; continue; } if (*s == '=') { ++s; while (*s && *s != ' ') out6[*s++ - '1'] = 1; } else if (*s == '*') { r36[(s[1] - '1') * 7] = .25f; s += 2; } else { r36[(s[0] - '1') * 6 + s[2] - '1'] = 1; s += 3; } }
}
inline int matchAlgo (const float* p)
{
    float r[36], o[6];
    for (int n = 0; n < (int) algos().size(); ++n) { algoRoutes (n, r, o); bool ok = true; for (int i = 0; i < 36 && ok; ++i) if (i % 7) ok = (r[i] > 0) == (p[P_ROUTE + i] > .001f); for (int i = 0; i < 6 && ok; ++i) ok = (o[i] > 0) == (p[op (i, oOut)] > .001f); if (ok) return n; }
    return -1;
}
}
