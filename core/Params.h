// Meowdulator parameter table: one list drives the engine, the plugin parameters and the window.
#pragma once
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
           xRevType, xRevSize, xRevDecay, xRevDamp, xRevPre, xRevMod, xRevShim, xRevHp, xRevLp, xRevMix, xOpPr, xOpGn, xOpMix, xOtt, xDmAmt, xDmMix, xEq, FXN = xEq + 4 * 5 };
constexpr int NP = P_FX + FXN;
inline int op (int i, int k) { return P_OP + i * OPN + k; }
inline int route (int from, int to) { return P_ROUTE + from * OPS + to; }   // from == to is the operator's own feedback
inline int eg (int e, int k) { return P_EG + e * EGN + k; }
inline int lfo (int l, int k) { return P_LFO + l * LFN + k; }
inline int mat (int s, int k) { return P_MAT + s * 4 + k; }
inline int step (int s, int k) { return P_STEP + s * 4 + k; }
inline int lane (int l, int s) { return P_LANE + l * STEPS + s; }
inline int fx (int k) { return P_FX + k; }
inline int eqp (int b, int k) { return P_FX + xEq + b * 5 + k; }

enum Unit { U_PCT, U_NUM, U_INT, U_TIME, U_CUT, U_HZ, U_CENT, U_SEMI, U_LFO, U_PAN, U_DB, U_MS, U_BI, U_RATIO, U_X, U_FHZ };
struct Info { std::string id, name, tip; float mn = 0, mx = 1, def = 0; bool integer = false; Unit unit = U_PCT; std::vector<std::string> ch; bool autom = true; };

inline std::vector<std::string> split (const char* s) { std::vector<std::string> v; std::string c; for (; *s; ++s) if (*s == '|') { v.push_back (c); c.clear(); } else c += *s; v.push_back (c); return v; }
#define MD_MODES "FM|Ring|Filter|Filter FM|Fold|Comb|Crush|Drive|Phaser"
#define MD_WAVES "Sine|Triangle|Saw|Square|Pulse 25|Half Sine|Full Sine|Organ|Hollow|Bell|Glass|Aah|Meow|Saw 5|Square 3|Sine 8-bit|Noise|Pitched Noise"
#define MD_DIVS "4 bars|2 bars|1 bar|1/2|1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32"
#define MD_SRCS "None|EG Filter|EG Pitch|EG Mod|LFO 1|LFO 2|LFO 3|Velocity|Key|Mod Wheel|Aftertouch|Bend|Random|Lane 1|Lane 2|Lane 3|Lane 4|Macro 1|Macro 2|Macro 3|Macro 4"
#define MD_DSTS "None|Pitch|Op 1 Pitch|Op 2 Pitch|Op 3 Pitch|Op 4 Pitch|Op 5 Pitch|Op 6 Pitch|Op 1 Level|Op 2 Level|Op 3 Level|Op 4 Level|Op 5 Level|Op 6 Level|Op 1 Bend|Op 2 Bend|Op 3 Bend|Op 4 Bend|Op 5 Bend|Op 6 Bend|Op 1 Tone|Op 2 Tone|Op 3 Tone|Op 4 Tone|Op 5 Tone|Op 6 Tone|FM Amount|Feedback|Cutoff|Resonance|Volume|Pan|LFO 1 Rate|LFO 2 Rate|LFO 3 Rate|Unison Detune|FX Drive|FX Chorus|FX Delay|FX Reverb"
enum Src { sNone, sEF, sEP, sEM, sL1, sL2, sL3, sVel, sKey, sMW, sAT, sBend, sRnd, sLane, sMacro = sLane + 4, NSRC = sMacro + 4 };
enum Dst { dNone, dPitch, dOpP, dOpL = dOpP + 6, dOpB = dOpL + 6, dOpT = dOpB + 6, dFM = dOpT + 6, dFb, dCut, dRes, dVol, dPan, dL1, dL2, dL3, dUni, dXDrv, dXCho, dXDly, dXRev, NDST };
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
            c (op (i, oMode), p + "mode", n + "Mode", MD_MODES, 0, "What this operator does with whatever is patched into it. FM bends its phase, Ring multiplies, Filter runs it through a filter that follows the note, Filter FM shakes that filter at audio speed, Fold wraps the wave over itself, Comb is a tuned string-like resonator, Crush lowers rate and bits, Drive saturates, Phaser moves notches through the sound.");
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
        c (P_POLY, "poly", "Polyphony", "8|16|32|64", 2, "Most voices at once. Unison uses several per note."); v[P_POLY].autom = false;
        f (P_UNI, "uni", "Unison", 1, 8, 1, U_INT, "Stacked copies of each note.");
        f (P_UDET, "udet", "Unison Detune", 0, 1, .25f, U_PCT, "How far apart the copies are tuned.");
        f (P_USPR, "uspr", "Unison Spread", 0, 1, .7f, U_PCT, "How wide the copies sit in stereo.");
        f (P_GLIDE, "glide", "Glide", 0, 1, 0, U_TIME, "Slide time between notes. Zero is off.");
        c (P_GLEG, "gleg", "Glide When", "Always|Overlap", 0, "Glide on every note, or only when notes overlap.");
        f (P_DRIFT, "drift", "Drift", 0, 1, .15f, U_PCT, "Tiny slow pitch wander per voice, so chords breathe.");
        f (P_BEND, "bend", "Bend Range", 0, 24, 2, U_INT, "Pitch bend range in semitones.");
        f (P_OCT, "oct", "Octave", -3, 3, 0, U_INT, "Shifts the whole sound by octaves.");
        c (P_PHASE, "phase", "Phase", "Restart|Random|Free", 0, "Restart makes every note start the same, best for punch. Random and Free sound more alive.");
        f (P_VEL, "vel", "Velocity", 0, 1, .5f, U_PCT, "How much playing harder raises the volume.");
        f (P_FMAMT, "fmamt", "FM Amount", 0, 2, 1, U_PCT, "Scales every cable between operators at once. The quickest way from soft to wild.");
        f (P_GATK, "gatk", "Attack All", -1, 1, 0, U_BI, "Moves the attack of every operator at once.");
        f (P_GDEC, "gdec", "Decay All", -1, 1, 0, U_BI, "Moves the decay and release of every operator at once. The fastest way from pluck to pad.");
        f (P_VOL, "vol", "Volume", 0, 1, .7f, U_PCT, "Output level, before the safety limiter.");
        f (P_TRIM, "trim", "Sound Trim", -24, 24, 0, U_DB, "Level match of this sound."); v[P_TRIM].autom = false;
        f (P_TUNE, "tune", "Master Tune", -100, 100, 0, U_CENT, "Tunes the whole synth in cents.");
        c (P_QUAL, "qual", "Quality", "Normal 2x|High 4x", 0, "Internal oversampling. High keeps extreme FM cleaner and uses about twice the CPU."); v[P_QUAL].autom = false;
        c (P_FON, "fon", "Filter On", OO, 0, "Switches the voice filter on or off.");
        c (P_FTYPE, "ftype", "Filter Type", "Low 12|Low 24|Ladder|Growl|Band|High 12|High 24|Notch|Peak", 1, "Ladder is round and creamy. Growl bites and screams when resonance is high.");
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
        for (int m = 0; m < 4; ++m) f (P_MACRO + m, "mac" + std::to_string (m + 1), "Macro " + std::to_string (m + 1), 0, 1, 0, U_PCT, "Free knob. Choose what it moves on the MATRIX page, then automate it from your DAW.");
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
            f (step (s, 3), p + "g", n + "Length", .1f, 2, 1, U_X, "Note length of this step, multiplied with Gate.");
        }
        for (int l = 0; l < LANES; ++l) for (int s = 0; s < STEPS; ++s) f (lane (l, s), "n" + std::to_string (l + 1) + "_" + std::to_string (s + 1), "Lane " + std::to_string (l + 1) + " Step " + std::to_string (s + 1), 0, 1, 0, U_PCT, "Motion value. Use Lane " + std::to_string (l + 1) + " as a source on the MATRIX page.");
        f (fx (xDrive), "xdrive", "Drive", 0, 1, 0, U_PCT, "Smooth tube-like saturation, level matched.");
        f (fx (xTrans), "xtrans", "Transistor", 0, 1, 0, U_PCT, "Heavier, slightly lopsided saturation with more low end weight.");
        f (fx (xFuzz), "xfuzz", "Fuzz", 0, 1, 0, U_PCT, "Dirty and loud. Above 80% it gets nasty on purpose.");
        f (fx (xDrvMix), "xdmix", "Drive Mix", 0, 1, 1, U_PCT, "Blend of driven and clean sound.");
        f (fx (xChoRate), "xcrate", "Chorus Rate", 0, 1, .35f, U_PCT, "Speed of the chorus.");
        f (fx (xChoDepth), "xcdep", "Chorus Depth", 0, 1, .5f, U_PCT, "How far the chorus swings.");
        f (fx (xChoMix), "xcmix", "Chorus Mix", 0, 1, 0, U_PCT, "Amount of chorus. Zero is off.");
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
        c (fx (xRevType), "xrtype", "Reverb Type", "Plate|Hall|Velvet|Room|Chamber|Arena", 1, "The kind of space.");
        f (fx (xRevSize), "xrsize", "Reverb Size", .3f, 1.5f, 1, U_X, "Size of the space.");
        f (fx (xRevDecay), "xrdec", "Reverb Decay", 0, 1, .55f, U_PCT, "How long the tail rings.");
        f (fx (xRevDamp), "xrdamp", "Reverb Damp", .5f, 1, .82f, U_CUT, "Highs above this fade first.");
        f (fx (xRevPre), "xrpre", "Pre Delay", 0, 200, 15, U_MS, "Gap before the reverb, keeps the hit clear.");
        f (fx (xRevMod), "xrmod", "Reverb Mod", 0, 1, .4f, U_PCT, "Slow movement in the tail.");
        f (fx (xRevShim), "xrshim", "Shimmer", 0, 1, 0, U_PCT, "Octave-up glow in the tail.");
        f (fx (xRevHp), "xrhp", "Reverb Low Cut", 0, .6f, .35f, U_CUT, "Keeps the reverb out of the bass.");
        f (fx (xRevLp), "xrlp", "Reverb High Cut", .5f, 1, .9f, U_CUT, "Softens the top of the reverb.");
        f (fx (xRevMix), "xrmix", "Reverb Mix", 0, 1, 0, U_PCT, "Amount of reverb. Zero is off.");
        f (fx (xOpPr), "xopr", "Opto Squeeze", 0, 100, 30, U_INT, "How hard the slow, smooth leveller works.");
        f (fx (xOpGn), "xogn", "Opto Gain", 0, 100, 50, U_INT, "Level after the leveller. 50 is neutral.");
        f (fx (xOpMix), "xomix", "Opto Mix", 0, 1, 0, U_PCT, "Amount of levelling. Zero is off.");
        f (fx (xOtt), "xott", "Upward Squeeze", 0, 1, 0, U_PCT, "Three band squeeze that lifts quiet detail. Big, bright and modern.");
        f (fx (xDmAmt), "xdmamt", "Multiband Amount", 0, 1, .5f, U_PCT, "Pushes all four bands harder.");
        f (fx (xDmMix), "xdmmix", "Multiband Mix", 0, 1, 0, U_PCT, "Blend of the four band compressor. Zero is off.");
        const float efr[4] = { .2f, .42f, .67f, .87f };
        for (int b = 0; b < 4; ++b)
        {
            const std::string p = "q" + std::to_string (b + 1), n = "EQ " + std::to_string (b + 1) + " ";
            c (eqp (b, 0), p + "on", n + "On", OO, 0, "Switches this EQ band on or off.");
            c (eqp (b, 1), p + "ty", n + "Type", "Peak|Low Shelf|High Shelf|Low Cut|High Cut|Notch", b == 0 ? 1 : b == 3 ? 2 : 0, "Shape of the band.");
            f (eqp (b, 2), p + "f", n + "Freq", 0, 1, efr[b], U_CUT, "Centre of the band. Drag the dot on the curve.");
            f (eqp (b, 3), p + "g", n + "Gain", -18, 18, 0, U_DB, "Boost or cut.");
            f (eqp (b, 4), p + "q", n + "Q", .2f, 8, 1, U_NUM, "Low is wide, high is narrow.");
        }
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
        case U_SEMI: std::snprintf (b, 40, "%+.0f st", v); break;
        case U_PAN: if (std::fabs (v) < .005f) return "C"; std::snprintf (b, 40, "%.0f%s", std::fabs (v) * 100, v < 0 ? "L" : "R"); break;
        case U_DB: std::snprintf (b, 40, "%+.1f dB", v); break;
        case U_MS: std::snprintf (b, 40, "%.0f ms", v); break;
        case U_RATIO: return v < .5f ? "0.5" : std::to_string ((int) std::lround (v));
        default: std::snprintf (b, 40, "%.2f", v);
    }
    return b;
}

// ---------- sounds as text: only what differs from the start values ----------
struct Patch { float p[NP]; Patch() { init(); } void init() { const auto& t = table(); for (int i = 0; i < NP; ++i) p[i] = t[(size_t) i].def; } };
inline bool isGlobal (int i) { return i == P_VOL || i == P_TUNE || i == P_POLY || i == P_QUAL || i == P_BEND; }   // belongs to the plugin, not to a sound
inline std::string toText (const float* p) { std::string s; const auto& t = table(); char b[64]; for (int i = 0; i < NP; ++i) if (! isGlobal (i) && std::fabs (p[i] - t[(size_t) i].def) > 1e-5f) { std::snprintf (b, 64, "%s=%.5g ", t[(size_t) i].id.c_str(), p[i]); s += b; } return s; }
inline void fromText (const std::string& s, float* p)   // unknown names and bad numbers are ignored
{
    const auto& t = table(); for (int i = 0; i < NP; ++i) if (! isGlobal (i)) p[i] = t[(size_t) i].def;
    size_t a = 0; while (a < s.size()) { size_t e = s.find_first_of (" \n\r\t", a); if (e == std::string::npos) e = s.size(); const size_t q = s.find ('=', a); if (q != std::string::npos && q < e) { const int i = find (s.substr (a, q - a)); if (i >= 0 && ! isGlobal (i)) p[i] = clampP (i, (float) std::atof (s.substr (q + 1, e - q - 1).c_str())); } a = e + 1; }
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
        { "Parallel Chain", "2>1 4>2 6>4 3>1 5>3 =1 *6 *5" }, { "Heard Chain", "6>5 5>4 4>3 3>2 2>1 =135 *6" }, { "All Together", "6>5 5>4 4>3 3>2 2>1 =123456" }, { "Purr Engine", "2>1 3>2 2>3 5>4 6>5 5>6 =14" } };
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
