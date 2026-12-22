// The Meowdulator window. One immediate-mode UI, drawn through a small Gfx interface, so the plugin (JUCE) and the web page
// run exactly the same code. No platform calls in here.
#pragma once
#include "../core/Engine.h"
#include "../core/Presets.h"
#include <map>
namespace meowd
{
using Col = uint32_t;   // 0xAARRGGBB
struct Gfx
{
    virtual ~Gfx() = default;
    virtual void rrect (float x, float y, float w, float h, float r, Col fill, Col line, float lw) = 0;
    virtual void path (const float* xy, int n, bool close, Col fill, Col line, float lw) = 0;
    virtual void arc (float cx, float cy, float r, float a0, float a1, Col c, float lw) = 0;   // radians, 0 = up, clockwise
    virtual void circle (float cx, float cy, float r, Col fill, Col line, float lw) = 0;
    virtual void text (const char* s, float x, float y, float w, float h, int align, float size, bool bold, Col c) = 0;   // align -1 left, 0 centre, 1 right
    virtual void wood (bool right, float x, float y, float w, float h) = 0;
};
struct Host
{
    virtual ~Host() = default;
    virtual void begin (int) {} virtual void set (int, float) = 0; virtual void end (int) {}
    virtual void note (int n, float v) = 0; virtual void wheel (float) {} virtual void bend (float) {}
    virtual void saveBlob (const std::string&) {} virtual std::string loadBlob() { return {}; }
    virtual void exportText (const std::string& name, const std::string&) { (void) name; } virtual void askImport() {}
    virtual void resetSize() {} virtual void openLink() {} virtual void panic() {}
};
inline Col al (Col c, float a) { return (c & 0xffffff) | ((Col) (clampf (a, 0, 1) * 255) << 24); }
inline Col mixc (Col a, Col b, float t) { Col o = 0xff000000; for (int s = 0; s < 24; s += 8) o |= (Col) (((a >> s) & 255) * (1 - t) + ((b >> s) & 255) * t) << s; return o; }
struct Theme { const char* name; Col ground, panel, sub, line, disp, text, dim, title, sel, selLine; };
inline const Theme* themes() { static const Theme t[3] = {
    { "Neon Navy", 0xff141433, 0xff1f1f4d, 0xff2c2c62, 0xff44447f, 0xff07080f, 0xfff1eee6, 0xffb9b6d6, 0xffe1cbf4, 0xff4a4796, 0xffcd92fe },
    { "Purple Soda Pop", 0xff0c0b10, 0xff18171e, 0xff24222d, 0xff3a3747, 0xff050608, 0xfff4f5f7, 0xffb0adbc, 0xffe1cbf4, 0xff3b1f5c, 0xffcd92fe },
    { "PurrOne", 0xff121212, 0xff1e1e1f, 0xff2a2a2b, 0xff424243, 0xff080808, 0xfff6f4ef, 0xffb4b1ab, 0xfff6f4ef, 0xff454442, 0xfff4efe6 } }; return t; }
inline Col opCol (int i) { static const Col c[6] = { 0xff02ebba, 0xff6cc9f5, 0xffcd92fe, 0xffff5aa5, 0xffffa600, 0xfffee400 }; return c[i]; }

class Ui
{
public:
    static constexpr float W = 1400, H = 860, CH = 36;
    float p[NP]; Live live; Host& host;
    struct Rect { float x, y, w, h; bool has (float a, float b) const { return a >= x && b >= y && a < x + w && b < y + h; } };
    std::vector<Rect> dyn;   // areas that move by themselves
    bool dirty = true; int zoomPct = 100;
    explicit Ui (Host& h) : host (h) { Patch q; std::copy (q.p, q.p + NP, p); }

    void loadSettings()
    {
        const std::string b = host.loadBlob(); size_t a = 0;
        while (a < b.size()) { size_t e = b.find ('\n', a); if (e == std::string::npos) e = b.size(); const std::string l = b.substr (a, e - a); a = e + 1;
            if (l.rfind ("theme ", 0) == 0) th = std::min (2, std::max (0, std::atoi (l.c_str() + 6))); else if (l.rfind ("tips ", 0) == 0) tips = l[5] == '1'; else if (l.rfind ("sound ", 0) == 0) addUser (l.substr (6)); else if (l.rfind ("fav ", 0) == 0) favs.push_back (l.substr (4)); }
        dirty = true;
    }
    void store() { std::string b = "theme " + std::to_string (th) + "\ntips " + (tips ? "1" : "0") + "\n"; for (auto& f : favs) b += "fav " + f + "\n"; for (auto& u : user) b += "sound " + u.name + "\t" + u.cat + "\t" + u.text + "\n"; host.saveBlob (b); }
    // text of one or many sounds; everything is checked, unknown parts are skipped
    int importText (const std::string& s) { int n = 0; size_t a = 0; while (a < s.size() && n < 2000) { size_t e = s.find ('\n', a); if (e == std::string::npos) e = s.size(); std::string l = s.substr (a, e - a); a = e + 1; if (! l.empty() && l.back() == '\r') l.pop_back(); if (l.rfind ("sound ", 0) == 0 && addUser (l.substr (6))) ++n; } if (n) { store(); if (n == 1) load (1000 + (int) user.size() - 1); } say (n ? std::to_string (n) + (n == 1 ? " sound added" : " sounds added") : "No Meowdulator sounds in that file"); dirty = true; return n; }
    std::string curName = "Start Here"; int cur = -1; bool edited = false;
    void load (int id) { const Preset* q = get (id); if (! q) return; snap(); fromText (q->text, p); pushAll(); cur = id; curName = q->name; edited = false; dirty = true; }

    // ----- input from the platform -----
    void mouse (int type, float x, float y, bool shift, int clicks, bool right) { mx = x; my = y; sh = shift; pressed = type == 1; released = type == 2; if (type == 1) { down = true; dbl = clicks == 2; rb = right; px = x; py = y; if (! popup.on) focus = 0; } if (type == 0 || type == 3) { ddx = x - lx; ddy = y - ly; } lx = x; ly = y; if (type == 1) ddx = ddy = 0; still = 0; tipOn = false; run(); if (type == 2) { down = false; if (act) { if (act < NP + 1) host.end (act - 1); act = 0; } released = false; kbUp(); } pressed = dbl = rb = false; ddx = ddy = 0; dirty = true; }
    void scroll (float d, float x, float y) { mx = lx = x; my = ly = y; whl = d; run(); whl = 0; dirty = true; }
    bool key (int c) { if (! focus) return false; if (c == 8) { if (! edit.empty()) edit.pop_back(); } else if (c == 13) { enter = true; run(); enter = false; } else if (c == 27) { focus = 0; dialog = 0; } else if (c >= 32 && c < 127 && edit.size() < 28 && c != '\t') edit += (char) c; dirty = true; return true; }
    bool typing() const { return focus != 0; }
    void leave() { mx = my = -1; dirty = true; }
    bool tick (float dt) { still += dt; time += dt; bool d = false; if (tips && ! tipOn && still > .9f && still < 3 && ! down && ! hoverTip.empty()) { tipOn = true; d = true; } if (msgT > 0) { msgT -= dt; if (msgT <= 0) d = true; } if (d) dirty = true; return dirty; }
    void draw (Gfx& gg) { g = &gg; frame(); g = nullptr; dirty = false; }
    void undo (int dir) { auto& a = dir < 0 ? un : re; auto& b = dir < 0 ? re : un; if (a.empty()) return; b.push_back (std::vector<float> (p, p + NP)); std::copy (a.back().begin(), a.back().end(), p); a.pop_back(); pushAll(); dirty = true; }
    void extNote (int n, bool on) { if (n >= 0 && n < 128) lit[n] = on; dirty = true; }
    int page = 0, sel = 1, th = 0; bool tips = true;

private:
    Gfx* g = nullptr; float mx = -1, my = -1, lx = 0, ly = 0, px = 0, py = 0, ddx = 0, ddy = 0, whl = 0, still = 0, time = 0; bool pressed = false, released = false, down = false, dbl = false, sh = false, rb = false, tipOn = false, enter = false, blocked = false;
    int act = 0, focus = 0; float acc = 0; std::string hoverTip, hoverHead, edit; std::string msg; float msgT = 0; Rect hoverR {};
    struct Popup { bool on = false; int id = -1; Rect r {}; std::vector<std::string> it; int curI = 0; int cols = 1; std::function<void (int)> cb; } popup; int dialog = 0;   // 1 settings, 2 save, 3 dice, 4 about, 5 guide
    std::vector<std::vector<float>> un, re; std::vector<Preset> user; std::vector<std::string> favs; bool lit[128] {}; int kbNote = -1; int laneTab = 0, eqSel = 1, catSel = 0, soundPage = 0, saveCat = 0, dragFrom = -1, scopeMode = 0; uint32_t seed = 77; float diceAmt = .35f; bool diceWhat[6] = { true, true, true, true, false, false };
    float pvw[OPS][256] {}, pmix[256] {}; std::vector<float> pvKey;
    const Theme& T() const { return themes()[th]; }

    void run() { g = nullptr; frame(); }
    void say (std::string s) { msg = std::move (s); msgT = 2.5f; dirty = true; }
    void snap() { un.emplace_back (p, p + NP); if (un.size() > 100) un.erase (un.begin()); re.clear(); edited = true; }
    void pushAll() { for (int i = 0; i < NP; ++i) if (! isGlobal (i)) host.set (i, p[i]); }
    void put (int i, float v) { v = clampP (i, v); if (v != p[i]) { p[i] = v; host.set (i, v); } }
    void once (int i, float v) { snap(); host.begin (i); put (i, v); host.end (i); }
    bool addUser (const std::string& l) { const size_t a = l.find ('\t'), b = a == std::string::npos ? a : l.find ('\t', a + 1); if (b == std::string::npos || user.size() >= 2000) return false; Patch q; fromText (l.substr (b + 1), q.p); std::string n; for (char c : l.substr (0, std::min<size_t> (a, 28))) if (c >= 32 && c < 127) n += c; if (n.empty()) return false; std::string ca; for (char c : l.substr (a + 1, std::min<size_t> (b - a - 1, 12))) if (std::isalpha ((unsigned char) c)) ca += c; user.push_back ({ n, ca.empty() ? "Lead" : ca, "Your sound.", toText (q.p) }); return true; }
    const Preset* get (int id) const { if (id >= 1000) return id - 1000 < (int) user.size() ? &user[(size_t) (id - 1000)] : nullptr; return id >= 0 && id < (int) presets().size() ? &presets()[(size_t) id] : nullptr; }
    std::vector<int> order() const { std::vector<int> v; for (int i = 0; i < (int) presets().size(); ++i) v.push_back (i); for (int i = 0; i < (int) user.size(); ++i) v.push_back (1000 + i); return v; }
    void stepSound (int d) { auto o = order(); int at = 0; for (size_t i = 0; i < o.size(); ++i) if (o[i] == cur) at = (int) i; load (o[(size_t) ((at + d + (int) o.size()) % (int) o.size())]); }

    // ----- drawing helpers (do nothing in the input pass) -----
    void box (float x, float y, float w, float h, float r, Col f, Col l = 0, float lw = 1) { if (g) g->rrect (x, y, w, h, r, f, l, lw); }
    void txt (const std::string& s, float x, float y, float w, float h, int a, float sz, Col c, bool b = false) { if (g) g->text (s.c_str(), x, y, w, h, a, sz, b, c); }
    void line (float x1, float y1, float x2, float y2, Col c, float lw = 1) { if (g) { const float q[4] = { x1, y1, x2, y2 }; g->path (q, 2, false, 0, c, lw); } }
    bool over (const Rect& r) const { return ! blocked && r.has (mx, my); }
    void tip (const Rect& r, const std::string& head, const std::string& t) { if (over (r) && ! down) { hoverTip = t; hoverHead = head; hoverR = r; } }
    void panel (float x, float y, float w, float h, const std::string& t, Col c = 0) { box (x, y, w, h, 8, T().panel, T().line); if (! t.empty()) txt (t, x + 12, y + 6, w - 24, 20, -1, 16, c ? c : T().title, true); }
    void disp (float x, float y, float w, float h) { box (x, y, w, h, 5, T().disp, T().line); }
    bool grab (int id, const Rect& r) { if (pressed && ! act && over (r)) { act = id; acc = 0; return true; } return false; }
    bool btn (const Rect& r, const std::string& s, bool on, const std::string& tp = {}, Col c = 0, float sz = 14) { const bool o = over (r); const Col k = c ? c : T().selLine; box (r.x, r.y, r.w, r.h, 5, on ? (c ? mixc (T().disp, c, .30f) : T().sel) : o ? mixc (T().sub, T().line, .5f) : T().sub, on ? k : T().line); txt (s, r.x + 3, r.y, r.w - 6, r.h, 0, sz, on ? T().text : T().dim, on); if (! tp.empty()) tip (r, s, tp); if (pressed && o && ! act) { act = 90000; return true; } return false; }
    void tipP (int i, const Rect& r) { const auto& f = table()[(size_t) i]; tip (r, f.name + "  " + format (i, p[i]), f.tip); }
    void menu (int i, const Rect& r, Col c = 0, float sz = 14)   // a choice as a drop-down
    {
        const auto& f = table()[(size_t) i]; const bool o = over (r); box (r.x, r.y, r.w, r.h, 5, o ? mixc (T().sub, T().line, .5f) : T().sub, T().line); txt (f.ch[(size_t) p[i]], r.x + 8, r.y, r.w - 22, r.h, -1, sz, c ? c : T().text, true);
        if (g) { const float a[6] = { r.x + r.w - 14, r.y + r.h / 2 - 2, r.x + r.w - 6, r.y + r.h / 2 - 2, r.x + r.w - 10, r.y + r.h / 2 + 3 }; g->path (a, 3, true, T().dim, 0, 0); }
        tipP (i, r); if (o && whl != 0) once (i, p[i] - (whl > 0 ? 1.f : -1.f));
        if (pressed && o && ! act) { act = 90001; open (r, f.ch, (int) p[i], [this, i] (int k) { once (i, (float) k); }); }
    }
    void open (const Rect& r, std::vector<std::string> it, int c, std::function<void (int)> cb) { popup.on = true; popup.it = std::move (it); popup.curI = c; popup.cb = std::move (cb); popup.cols = popup.it.size() > 24 ? 3 : popup.it.size() > 12 ? 2 : 1; const float cw = std::max (r.w, 118.f), rows = std::ceil ((float) popup.it.size() / popup.cols); popup.r = { r.x, r.y + r.h + 3, cw * popup.cols + 8, rows * 22 + 8 }; if (popup.r.y + popup.r.h > H - 8) popup.r.y = std::max (8.f, H - 8 - popup.r.h); if (popup.r.x + popup.r.w > W - CH - 4) popup.r.x = W - CH - 4 - popup.r.w; }
    void drag (int i, float per)   // vertical drag, double click resets, wheel steps
    {
        const auto& f = table()[(size_t) i]; if (act != i + 1) return; const float rng = f.mx - f.mn; acc += -ddy * (sh ? .15f : 1.f) / per + ddx * (sh ? .15f : 1.f) / per * .5f;
        if (f.integer || f.unit == U_RATIO) { const float st = 1 / rng * (rng < 9 ? .5f : 1.f); while (acc > st) { put (i, p[i] + 1); acc -= st; } while (acc < -st) { put (i, p[i] - 1); acc += st; } } else { put (i, p[i] + acc * rng); acc = 0; }
    }
    void ctl (int i, const Rect& r, float per = 170)
    {
        const auto& f = table()[(size_t) i]; tipP (i, r); if (over (r) && whl != 0) { host.begin (i); put (i, p[i] + (f.integer || f.unit == U_RATIO ? (whl > 0 ? 1.f : -1.f) : whl * (f.mx - f.mn) * (sh ? .004f : .02f))); host.end (i); edited = true; }
        if (pressed && over (r) && ! act) { snap(); act = i + 1; acc = 0; host.begin (i); if (dbl || rb) { put (i, f.def); } } else drag (i, per);
    }
    void knob (int i, float x, float y, float w, Col c, const char* lab, float d = 38)   // label, knob, value: 74 px high
    {
        const auto& f = table()[(size_t) i]; const float cx = x + w / 2, cy = y + 19 + d / 2, r = d / 2, n = (p[i] - f.mn) / (f.mx - f.mn), a0 = -2.4f, a = a0 + 4.8f * n; const bool bi = f.mn < 0; const Rect rc { x, y, w, d + 34 }; const bool hot = act == i + 1 || over (rc);
        ctl (i, rc); if (! g) return;
        txt (lab, x - 4, y - 1, w + 8, 14, 0, 13, hot ? T().text : T().dim);
        g->arc (cx, cy, r, -2.4f, 2.4f, T().line, 3.5f); const float z = bi ? 0 : a0; if (std::fabs (a - z) > .02f) g->arc (cx, cy, r, std::min (z, a), std::max (z, a), c, 3.5f);
        g->circle (cx, cy, r - 5, mixc (T().sub, 0xffffffff, hot ? .14f : .06f), mixc (T().disp, T().line, .4f), 1); line (cx + std::sin (a) * (r - 14), cy - std::cos (a) * (r - 14), cx + std::sin (a) * (r - 6), cy - std::cos (a) * (r - 6), T().text, 2.4f);
        txt (format (i, p[i]), x - 4, y + 19 + d - 4, w + 8, 14, 0, 12.5f, c);
    }
    void toggle (int i, const Rect& r, const std::string& s, Col c = 0) { if (btn (r, s, p[i] > .5f, {}, c)) once (i, p[i] > .5f ? 0.f : 1.f); tipP (i, r); }
    void segs (int i, float x, float y, float w, float h, int cols, Col c = 0) { const auto& f = table()[(size_t) i]; for (int k = 0; k < (int) f.ch.size(); ++k) { const Rect r { x + (k % cols) * (w + 3) / cols, y + (k / cols) * (h + 3), (w + 3) / cols - 3, h }; if (btn (r, f.ch[(size_t) k], (int) p[i] == k, {}, c, 13)) once (i, (float) k); tipP (i, r); } }
    void curve (const std::vector<float>& q, Col c, float lw, float baseY = -1) { if (! g || q.size() < 4) return; if (baseY >= 0) { auto f = q; f.push_back (q[q.size() - 2]); f.push_back (baseY); f.push_back (q[0]); f.push_back (baseY); g->path (f.data(), (int) f.size() / 2, true, al (c, .16f), 0, 0); } g->path (q.data(), (int) q.size() / 2, false, 0, c, lw); }

    // ----- the frame -----
    void frame()
    {
        hoverTip.clear(); dyn.clear(); blocked = popup.on || dialog; box (0, 0, W, H, 0, T().ground); if (g) { g->wood (false, 0, 0, CH, H); g->wood (true, W - CH, 0, CH, H); }
        if (pressed && dbl && ! blocked && (mx < CH || mx > W - CH)) host.resetSize();
        header(); switch (page) { case 0: pgOps(); break; case 1: pgShape(); break; case 2: pgMatrix(); break; case 3: pgSteps(); break; case 4: pgFx(); break; default: pgSounds(); }
        meters(); strip(); blocked = popup.on; if (dialog) dialogs(); blocked = false; if (popup.on) doPopup();
        if (msgT > 0) { box (W / 2 - 170, 690, 340, 32, 8, T().sel, T().selLine); txt (msg, W / 2 - 165, 690, 330, 32, 0, 16, T().text, true); }
        if (tipOn && ! hoverTip.empty() && g) bubble();
    }
    void cat (float x, float y, float s) { if (! g) return; auto P = [&] (std::initializer_list<float> l, Col f, Col ln) { std::vector<float> v; int k = 0; for (float a : l) v.push_back (k++ % 2 ? y + (a + 22) * s : x + (a + 232) * s); g->path (v.data(), (int) v.size() / 2, true, f, ln, 12 * s); };
        P ({ -210,0, -81,74, -40,61, 0,57, 40,61, 81,74, 210,0, 208,185, 199,238, 174,285, 135,328, 80,365, 0,395, -80,365, -135,328, -174,285, -199,238, -208,185 }, 0xff0e0d0c, 0xfff4efe6);
        for (float m : { 1.f, -1.f }) P ({ m*153,164, m*120,163, m*84,180, m*53,208, m*33,243, m*68,245, m*104,234, m*136,207 }, 0xfff4efe6, 0); }
    void header()
    {
        cat (48, 12, .098f); txt ("MEOWDULATOR", 100, 9, 220, 30, -1, 29, T().text, true); txt ("Studio 87   six operator synth", 101, 37, 220, 16, -1, 14, T().title);
        const Rect nm { 372, 14, 270, 36 }; if (btn ({ 334, 14, 34, 36 }, "<", false, "Previous sound.")) stepSound (-1); if (btn ({ 646, 14, 34, 36 }, ">", false, "Next sound.")) stepSound (1);
        box (nm.x, nm.y, nm.w, nm.h, 5, T().disp, over (nm) ? T().selLine : T().line); const Preset* q = get (cur); txt (curName + (edited ? " *" : ""), nm.x + 10, nm.y, nm.w - 80, nm.h, -1, 19, T().text, true); txt (q ? q->cat : "", nm.x + nm.w - 72, nm.y, 64, nm.h, 1, 14, opCol (0)); tip (nm, curName, "Click to open the sound browser. A star means you changed something."); if (pressed && over (nm) && ! act) { act = 90002; page = 5; }
        if (btn ({ 688, 14, 52, 36 }, "Save", false, "Save this sound with your own name.")) { dialog = 2; focus = 1; edit = curName; }
        if (btn ({ 744, 14, 48, 36 }, "Undo", false, "Take back the last change (up to 100).", 0, 13)) undo (-1); if (btn ({ 796, 14, 48, 36 }, "Redo", false, "Bring it back.", 0, 13)) undo (1);
        if (btn ({ 848, 14, 48, 36 }, "Dice", false, "Make a random variation. You choose what may change and how much.", opCol (3))) dialog = 3;
        static const char* pg[6] = { "OPERATORS", "SHAPE", "MATRIX", "STEPS", "FX", "SOUNDS" }; static const char* pt[6] = { "The six operators, how they are patched, and the envelope of the selected one.", "Filter, envelopes, LFOs and voice settings.", "Twelve modulation slots, every cable as a number, and the macros.", "Arpeggiator, step sequencer and motion lanes.", "Drive, EQ, chorus, dynamics, delay and reverb.", "All sounds, yours too." };
        float x = 910; const float w[6] = { 84, 58, 62, 54, 38, 64 }; for (int i = 0; i < 6; ++i) { if (btn ({ x, 14, w[i], 36 }, pg[i], page == i, pt[i])) page = i; x += w[i] + 3; }
        if (btn ({ 1292, 14, 66, 36 }, "Settings", false, "Look, info bubbles, quality, guide and about.", 0, 13)) dialog = 1;
    }
    void meters()
    {
        const float x = 1298, y = 66, h = 660; panel (x, y, 60, h, ""); txt ("OUT", x, y + 5, 60, 16, 0, 14, T().title, true); dyn.push_back ({ x, y, 60, h }); auto Y = [&] (float db) { return y + 44 + (h - 84) * clampf ((6 - db) / 66, 0, 1); };
        for (int c = 0; c < 2; ++c) { const float db = 20 * std::log10 ((c ? live.pkR : live.pkL) + 1e-6f), bx = x + 7 + c * 12; box (bx, Y (6), 9, Y (-60) - Y (6), 2, T().disp); auto seg = [&] (float a, float b, Col k) { if (db > a) box (bx, Y (std::min (db, b)), 9, Y (a) - Y (std::min (db, b)), 1, k); }; seg (-60, -12, 0xff6cc9f5); seg (-12, 0, 0xffa43dff); seg (0, 6, 0xffff1383); }
        for (int d : { 6, 0, -6, -12, -18, -24, -36, -48, -60 }) { line (x + 31, Y ((float) d), x + 35, Y ((float) d), T().dim); txt (std::to_string (d), x + 35, Y ((float) d) - 7, 22, 14, 1, 12, d >= 0 ? 0xffff5aa5 : d >= -12 ? 0xffcd92fe : 0xff6cc9f5); }
        const float pk = 20 * std::log10 (std::max (live.pkL, live.pkR) + 1e-6f); char b[16]; if (pk < -60) std::snprintf (b, 16, "-inf"); else std::snprintf (b, 16, "%.1f", pk); txt (b, x, y + 22, 60, 16, 0, 13, pk > 0 ? 0xffff5aa5 : pk > -12 ? 0xffcd92fe : 0xff6cc9f5);
        txt ("dB", x, y + h - 36, 60, 14, 0, 12, T().dim); txt (std::to_string (live.voices) + " v", x, y + h - 20, 60, 14, 0, 13, T().title);
        tip ({ x, y, 60, h }, "Output", "Real output level in dB. Blue is safe, purple is loud, pink is at the limit. A safety limiter always sits at the end. The number at the bottom is how many voices are playing.");
    }
    void strip()
    {
        const float y = 734, h = 116; panel (44, y, 1314, h, ""); 
        auto wheel = [&] (int id, float x, const char* n, float& v, bool spring, const std::string& t) { const Rect r { x, y + 22, 24, 84 }; box (r.x, r.y, r.w, r.h, 5, T().disp, T().line); const float vy = r.y + 8 + (r.h - 16) * (spring ? .5f - v * .5f : 1 - v); box (r.x + 3, vy - 6, r.w - 6, 12, 3, T().title); txt (n, x - 10, y + 5, 44, 14, 0, 13, T().dim); tip (r, n, t); grab (id, r); if (act == id) { v = clampf (v - ddy / 34 * (spring ? 1.f : .5f), spring ? -1.f : 0.f, 1); if (released && spring) v = 0; if (spring) host.bend (v); else host.wheel (v); } };
        wheel (80001, 58, "Bend", wb, true, "Pitch bend. Springs back."); wheel (80002, 94, "Mod", wm, false, "Mod wheel. Adds vibrato, and works as a source on the MATRIX page.");
        const float kx = 130; const int id[9] = { P_FMAMT, P_GATK, P_GDEC, P_MACRO, P_MACRO + 1, P_MACRO + 2, P_MACRO + 3, P_GLIDE, P_VOL }; const char* nm[9] = { "FM Amount", "Attack", "Decay", "Macro 1", "Macro 2", "Macro 3", "Macro 4", "Glide", "Volume" };
        for (int i = 0; i < 9; ++i) knob (id[i], kx + i * 55, y + 14, 53, i < 3 ? opCol (0) : i < 7 ? opCol (4) : opCol (1), nm[i], 42);
        const float x0 = 652, ww = 24.3f; if (btn ({ 630, y + 14, 18, 40 }, "+", false, "Keyboard one octave up.")) kbOct = std::min (6, kbOct + 1); if (btn ({ 630, y + 60, 18, 40 }, "-", false, "Keyboard one octave down.")) kbOct = std::max (0, kbOct - 1);
        static const int wk[7] = { 0, 2, 4, 5, 7, 9, 11 }; static const int bk[7] = { 1, 3, -1, 6, 8, 10, -1 }; int hit = -1; const int base = 12 * (kbOct + 1); const Rect all { x0, y + 10, ww * 28.7f, 96 };
        for (int i = 0; i < 28; ++i) { const int n = base + 12 * (i / 7) + wk[i % 7]; const Rect r { x0 + i * ww, y + 10, ww - 1, 96 }; if (n > 127) continue; box (r.x, r.y, r.w, r.h, 3, lit[n] || kbNote == n ? opCol (0) : 0xffeeeae0, 0xff16151a); if (i % 7 == 0) txt ("C" + std::to_string (n / 12 - 1), r.x, r.y + 78, r.w, 14, 0, 11, 0xff3a3744); if (over (r)) hit = n; }
        for (int i = 0; i < 28; ++i) { if (bk[i % 7] < 0) continue; const int n = base + 12 * (i / 7) + bk[i % 7]; const Rect r { x0 + (i + 1) * ww - 7.5f, y + 10, 15, 58 }; if (n > 127) continue; box (r.x, r.y, r.w, r.h, 2, lit[n] || kbNote == n ? opCol (0) : 0xff141318, 0xff000000); if (over (r)) hit = n; }
        if (grab (80003, all)) {} if (act == 80003 && down && ! released) { if (hit >= 0 && hit != kbNote) { kbUp(); kbNote = hit; host.note (hit, clampf (.45f + .55f * (my - y - 10) / 96, .3f, 1)); } }
    }
    float wb = 0, wm = 0; int kbOct = 2;
    void kbUp() { if (kbNote >= 0) { host.note (kbNote, 0); kbNote = -1; } }

    void refreshPreview()
    {
        std::vector<float> k; for (int i = 0; i < P_VMODE; ++i) k.push_back (p[i]); k.push_back (p[P_FMAMT]); if (k == pvKey) return; pvKey = k; Engine::preview (p, pvw, pmix);
    }
    void wave (const float* w, float x, float y, float ww, float h, Col c, float gain, float lw = 2) { if (! g) return; std::vector<float> q; float pk = .05f; for (int i = 0; i < 256; ++i) pk = std::max (pk, std::fabs (w[i])); const float k = gain / pk; for (int i = 0; i <= 128; ++i) { q.push_back (x + ww * i / 128); q.push_back (y + h / 2 - clampf (w[std::min (255, i * 2)] * k, -1, 1) * h * .44f); } line (x, y + h / 2, x + ww, y + h / 2, al (T().line, .7f)); curve (q, c, lw, y + h / 2); }

    void pgOps()
    {
        if (g) refreshPreview(); const float y0 = 66, lh = 105;
        for (int i = 0; i < OPS; ++i)
        {
            const float x = 44, y = y0 + i * (lh + 6), w = 552; const Col c = opCol (i); const bool on = p[op (i, oOn)] > .5f, s = sel == i; const Col k = on ? c : T().dim;
            box (x, y, w, lh, 8, s ? mixc (T().panel, c, .10f) : T().panel, s ? c : T().line, s ? 1.6f : 1);
            const Rect bd { x + 8, y + 10, 34, 34 }; if (g) g->circle (bd.x + 17, bd.y + 17, 16, on ? c : T().sub, on ? 0 : T().line, 1); txt (std::to_string (i + 1), bd.x, bd.y, 34, 34, 0, 22, on ? 0xff101018 : T().dim, true); tip (bd, "Operator " + std::to_string (i + 1), "Click to edit this operator on the right.");
            if (btn ({ x + 9, y + 66, 32, 22 }, on ? "On" : "Off", on, {}, c, 13)) once (op (i, oOn), on ? 0.f : 1.f); tipP (op (i, oOn), { x + 9, y + 66, 32, 22 });
            disp (x + 50, y + 9, 128, lh - 18); wave (pvw[i], x + 53, y + 11, 122, lh - 22, k, on ? .3f + .7f * p[op (i, oLevel)] : 0); tip ({ x + 50, y + 9, 128, lh - 18 }, "Wave of operator " + std::to_string (i + 1), "What this operator puts out with everything patched into it. It reacts to every knob.");
            menu (op (i, oMode), { x + 188, y + 10, 92, 26 }, c); menu (op (i, oWave), { x + 284, y + 10, 108, 26 });
            // ratio: big number, drag for whole steps, small field for fine
            const bool fx = p[op (i, oFixed)] > .5f; const int rp = op (i, fx ? oHz : oCoarse); const Rect rr { x + 188, y + 44, 92, 34 }; box (rr.x, rr.y, rr.w, rr.h, 5, T().disp, over (rr) || act == rp + 1 ? c : T().line); char b[24]; if (fx) std::snprintf (b, 24, "%s", fmtHz (fixHz (p[rp])).c_str()); else std::snprintf (b, 24, "x %.2f", ratioOf (p[op (i, oCoarse)], p[op (i, oFine)])); txt (b, rr.x, rr.y, rr.w, rr.h, 0, fx ? 18 : 23, k, true); ctl (rp, rr, fx ? 400.f : 260.f); txt (fx ? "Fixed" : "Ratio", x + 188, y + 81, 92, 14, 0, 13, T().dim);
            // level: horizontal fader with the live envelope glowing inside
            const Rect lv { x + 292, y + 50, 180, 22 }; const float n = p[op (i, oLevel)]; box (lv.x, lv.y, lv.w, lv.h, 5, T().disp, T().line); box (lv.x + 2, lv.y + 2, std::max (0.f, (lv.w - 4) * n), lv.h - 4, 4, al (k, .42f)); { const float a = std::sqrt (clampf (live.lev[i], 0, 1)); box (lv.x + 2, lv.y + 8, (lv.w - 4) * a, lv.h - 16, 2, k); dyn.push_back (lv); }
            box (lv.x + (lv.w - 8) * n, lv.y - 4, 8, lv.h + 8, 3, T().text, T().disp); hfader (op (i, oLevel), lv); txt ("Level", lv.x, y + 81, 60, 14, -1, 13, T().dim); txt (format (op (i, oLevel), n), lv.x + 100, y + 81, 80, 14, 1, 13, k);
            menuBtn (i, { x + 398, y + 10, 74, 26 });
            knob (op (i, oOut), x + 484, y + 16, 58, k, "To Out");
            if (pressed && Rect { x, y, w, lh }.has (mx, my) && ! blocked && sel != i) sel = i;
        }
        patchMap (604, 66, 408, 400); scope (604, 474, 408, 252); detail (1020, 66, 270, 660);
    }
    void menuBtn (int i, const Rect& r) { const int f = op (i, oFixed); if (btn (r, p[f] > .5f ? "Fixed Hz" : "Follows key", p[f] > .5f, {}, opCol (i), 12.5f)) once (f, p[f] > .5f ? 0.f : 1.f); tipP (f, r); }
    void hfader (int i, const Rect& r) { tipP (i, r); if (over (r) && whl != 0) { host.begin (i); put (i, p[i] + whl * .02f); host.end (i); edited = true; } if (pressed && over (r) && ! act) { snap(); act = i + 1; host.begin (i); if (dbl) { put (i, table()[(size_t) i].def); return; } } if (act == i + 1 && (pressed || ddx != 0)) { const auto& f = table()[(size_t) i]; if (sh) put (i, p[i] + ddx / r.w * .2f * (f.mx - f.mn)); else put (i, f.mn + clampf ((mx - r.x - 4) / (r.w - 8), 0, 1) * (f.mx - f.mn)); } }

    void patchMap (float x, float y, float w, float h)
    {
        panel (x, y, w, h, "Patch map"); const int m = matchAlgo (p); const int na = (int) algos().size();
        auto setA = [this] (int n) { snap(); float r[36], o[6]; algoRoutes (n, r, o); for (int i = 0; i < 36; ++i) { float v = r[i]; if (v > 0 && p[P_ROUTE + i] > .001f) v = p[P_ROUTE + i]; put (P_ROUTE + i, v); } for (int i = 0; i < 6; ++i) put (op (i, oOut), o[i] > 0 ? std::max (p[op (i, oOut)] > .001f ? p[op (i, oOut)] : 1.f, .05f) : 0.f); };
        if (btn ({ x + 130, y + 6, 24, 24 }, "<", false, "Previous template.")) setA ((m < 0 ? 0 : m + na - 1) % na); if (btn ({ x + w - 34, y + 6, 24, 24 }, ">", false, "Next template.")) setA ((m + 1) % na);
        const Rect nr { x + 158, y + 6, w - 196, 24 }; std::vector<std::string> it; for (int i = 0; i < na; ++i) it.push_back (std::to_string (i + 1) + "  " + algos()[(size_t) i].name); if (btn (nr, m < 0 ? "Your own patch" : it[(size_t) m], false, "40 ready routings. Pick one, then change it: drag from a circle to another circle to add a cable, drag a cable's number up or down for its depth, double click the number to remove it.")) open (nr, it, m, setA);
        const float dx = x + 8, dy = y + 36, dw = w - 16, dh = h - 44; disp (dx, dy, dw, dh);
        // place operators by how far they are from the output
        int dep[OPS]; for (int i = 0; i < OPS; ++i) dep[i] = p[op (i, oOut)] > .001f ? 0 : 99; for (int k = 0; k < OPS; ++k) for (int i = 0; i < OPS; ++i) for (int j = 0; j < OPS; ++j) if (i != j && p[route (i, j)] > .001f && dep[j] < 99) dep[i] = std::min (dep[i], dep[j] + 1);
        int mxd = 0; for (int d : dep) if (d < 99) mxd = std::max (mxd, d); for (int& d : dep) if (d == 99) d = mxd < 5 ? ++mxd, mxd : 5; 
        float nx[OPS], ny[OPS]; const float outY = dy + dh - 22, rowH = std::min (92.f, (dh - 112) / std::max (1, mxd)); for (int d = 0; d <= mxd; ++d) { int c = 0; for (int q : dep) c += q == d; int k = 0; for (int i = 0; i < OPS; ++i) if (dep[i] == d) { nx[i] = dx + dw * (k + .5f) / c + (c == 1 && mxd > 2 ? (d % 2 ? 34.f : -34.f) : 0) + (c > 1 && d % 2 ? 14.f : 0); ny[i] = outY - 52 - d * rowH; ++k; } }
        const Rect ob { dx + 10, outY - 6, dw - 20, 20 }; box (ob.x, ob.y, ob.w, ob.h, 5, dragFrom >= 0 && ob.has (mx, my) ? T().sel : T().sub, T().line); txt ("OUT", ob.x, ob.y, ob.w, ob.h, 0, 13, T().title, true);
        int hov = -1; for (int i = 0; i < OPS; ++i) if ((mx - nx[i]) * (mx - nx[i]) + (my - ny[i]) * (my - ny[i]) < 22 * 22 && ! blocked) hov = i;
        struct H { int id; float x, y; Col c; }; std::vector<H> hs;
        auto cable = [&] (float ax, float ay, float bx, float by, float bow, Col c, float a, int id, float live_) { if (g) { std::vector<float> q; const float ex = bx - ax, ey = by - ay, L = std::max (1.f, std::sqrt (ex * ex + ey * ey)), cx = (ax + bx) / 2 - ey / L * bow, cy = (ay + by) / 2 + ex / L * bow; for (int i = 0; i <= 20; ++i) { const float t = i / 20.f, u = 1 - t; q.push_back (u * u * ax + 2 * u * t * cx + t * t * bx); q.push_back (u * u * ay + 2 * u * t * cy + t * t * by); } curve (q, al (c, .35f + .65f * std::sqrt (clampf (live_, 0, 1))), 1.5f + 4 * a); }
            const float ex = bx - ax, ey = by - ay, L = std::max (1.f, std::sqrt (ex * ex + ey * ey)); if (id >= 0) hs.push_back ({ id, (ax + bx) / 2 - ey / L * bow * .5f, (ay + by) / 2 + ex / L * bow * .5f, c }); };
        for (int i = 0; i < OPS; ++i) { const float o = p[op (i, oOut)]; if (o > .001f) cable (nx[i], ny[i] + 18, nx[i], outY - 6, 0, opCol (i), o * .7f, -1, live.lev[i]); }
        for (int i = 0; i < OPS; ++i) for (int j = 0; j < OPS; ++j) if (i != j && p[route (i, j)] > .001f) { const bool back = p[route (j, i)] > .001f; cable (nx[i], ny[i], nx[j], ny[j], back ? 34.f : std::fabs (ny[i] - ny[j]) < 4 ? -44.f : std::abs (dep[i] - dep[j]) > 1 ? 46.f : 0.f, opCol (i), p[route (i, j)], route (i, j), live.lev[i]); }
        for (int i = 0; i < OPS; ++i)
        {
            const bool on = p[op (i, oOn)] > .5f; const Col c = on ? opCol (i) : T().dim; if (g) { g->circle (nx[i], ny[i], 19, mixc (T().disp, c, sel == i ? .55f : .22f), c, sel == i ? 3.f : 2.f); }
            txt (std::to_string (i + 1), nx[i] - 19, ny[i] - 17, 38, 20, 0, 19, T().text, true); txt (table()[(size_t) op (i, oMode)].ch[(size_t) p[op (i, oMode)]], nx[i] - 28, ny[i] + 1, 56, 12, 0, 10.5f, T().text);
            const float fb = p[route (i, i)]; const Rect fr { nx[i] + 14, ny[i] - 32, 40, 20 }; if (g) { g->arc (nx[i] + 14, ny[i] - 17, 9, -1.9f, 1.6f, al (c, fb > .001f ? .4f + fb * .6f : .28f), 1.5f + 3 * fb); } if (fb > .001f || over (fr)) txt (std::to_string ((int) (fb * 100)), nx[i] + 26, ny[i] - 30, 28, 13, -1, 11.5f, c); ctl (route (i, i), fr, 140);
        }
        for (auto& k : hs) { const Rect r { k.x - 15, k.y - 9, 30, 18 }; box (r.x, r.y, r.w, r.h, 9, T().panel, over (r) || act == k.id + 1 ? T().text : k.c); txt (std::to_string ((int) std::lround (p[k.id] * 100)), r.x, r.y, r.w, r.h, 0, 12, k.c, true); if (pressed && dbl && over (r) && ! act) { snap(); act = 90003; put (k.id, 0); } else { ctl (k.id, r, 140); if (act == k.id + 1 && p[k.id] < .01f) put (k.id, .01f); } }
        if (pressed && hov >= 0 && ! act) { act = 80010; dragFrom = hov; sel = hov; }
        if (act == 80010) { if (std::fabs (mx - px) + std::fabs (my - py) > 8) line (nx[dragFrom], ny[dragFrom], mx, my, opCol (dragFrom), 3); if (released) { if (hov >= 0 && hov != dragFrom) { if (p[route (dragFrom, hov)] < .001f) { snap(); put (route (dragFrom, hov), .8f); } } else if (ob.has (mx, my)) { snap(); put (op (dragFrom, oOut), p[op (dragFrom, oOut)] > .001f ? 0.f : 1.f); } dragFrom = -1; } }
        else dragFrom = -1;
        tip (ob, "Output", "Drag a circle here to hear that operator directly. Drag it here again to take it out."); if (hov >= 0 && ! down) { hoverHead = "Operator " + std::to_string (hov + 1); hoverTip = "Drag to another circle to patch it in there, or to OUT to hear it. The small loop at the top right is its feedback: drag that up and down."; hoverR = { nx[hov] - 20, ny[hov] - 20, 40, 40 }; }
        dyn.push_back ({ dx, dy, dw, dh });
    }

    void scope (float x, float y, float w, float h)
    {
        panel (x, y, w, h, scopeMode ? "Spectrum" : "Scope"); if (btn ({ x + w - 156, y + 6, 70, 22 }, "Wave", ! scopeMode, "The sound as a wave, locked to the note.")) scopeMode = 0; if (btn ({ x + w - 82, y + 6, 72, 22 }, "Spectrum", scopeMode == 1, "The harmonics in the sound, from 20 Hz to 20 kHz.")) scopeMode = 1;
        const float dx = x + 8, dy = y + 34, dw = w - 16, dh = h - 42; disp (dx, dy, dw, dh); dyn.push_back ({ dx, dy, dw, dh }); if (! g) return; const float* b = live.scope; const int s0 = live.sw; auto at = [&] (int i) { return b[(s0 + i) & 2047]; };
        float pk = 0; for (int i = 0; i < 2048; ++i) pk = std::max (pk, std::fabs (b[i]));
        if (! scopeMode)
        {
            for (int d : { 0, -6, -12 }) { const float a = std::pow (10.f, d / 20.f) * dh * .46f; for (float s : { -1.f, 1.f }) line (dx, dy + dh / 2 + s * a, dx + dw, dy + dh / 2 + s * a, al (T().line, .6f)); txt (std::to_string (d) + " dB", dx + 4, dy + dh / 2 - a + (d == 0 ? 1.f : -13.f), 50, 12, -1, 11, 0xff6cc9f5); }
            std::vector<float> q; if (pk < .001f) { for (int i = 0; i <= 256; ++i) { q.push_back (dx + dw * i / 256); q.push_back (dy + dh / 2 - pmix[i % 256] * dh * .4f); } curve (q, al (T().dim, .7f), 1.5f); txt ("one cycle, play a note to see it live", dx, dy + dh - 18, dw - 6, 14, 1, 12, T().title); return; }
            const float per = clampf (webSr / std::max (20.f, live.hz), 24, 700); const int len = (int) std::min (1200.f, per * 3); int tr = 0; float best = -9; for (int i = 1; i < 2048 - len - 4 && i < per * 2 + 2; ++i) if (at (i - 1) <= 0 && at (i) > 0) { const float sl = at (i + 2) - at (i - 1); if (sl > best) { best = sl; tr = i; } } for (int i = 0; i <= 300; ++i) { const float f = i * len / 300.f; const int k = (int) f; q.push_back (dx + dw * i / 300); q.push_back (dy + dh / 2 - clampf (at (tr + k) + (at (tr + k + 1) - at (tr + k)) * (f - k), -1.05f, 1.05f) * dh * .46f); } curve (q, opCol (0), 2);
        }
        else
        {
            static float re_[2048], im_[2048], smo[2048] {}; for (int i = 0; i < 2048; ++i) { re_[i] = at (i) * (.5f - .5f * std::cos (TAU * i / 2048)); im_[i] = 0; } fft (re_, im_, 2048); auto X = [&] (float hz) { return dx + dw * std::log10 (hz / 20) / 3; }; auto Yd = [&] (float d) { return dy + 6 + (dh - 26) * clampf (-d / 90, 0, 1); };
            for (int hz : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }) { line (X ((float) hz), dy, X ((float) hz), dy + dh - 16, al (T().line, .5f)); txt (hz >= 1000 ? std::to_string (hz / 1000) + "k" : std::to_string (hz), X ((float) hz) - 15, dy + dh - 15, 30, 13, 0, 11, 0xffffa600); } for (int d : { 0, -30, -60 }) { line (dx, Yd ((float) d), dx + dw, Yd ((float) d), al (T().line, .5f)); txt (std::to_string (d) + " dB", dx + 4, Yd ((float) d), 50, 12, -1, 11, 0xff6cc9f5); }
            std::vector<float> q; for (int i = 0; i <= 200; ++i) { const float f0 = 20 * std::pow (1000.f, i / 200.f), f1 = 20 * std::pow (1000.f, (i + 1) / 200.f); int a = (int) (f0 * 2048 / webSr), e = std::max (a + 1, (int) (f1 * 2048 / webSr)); float m = 0; if (e - a == 1) { const float t = f0 * 2048 / webSr - a; auto mg = [&] (int k) { k = std::min (1023, k); return std::sqrt (re_[k] * re_[k] + im_[k] * im_[k]); }; m = mg (a) * (1 - t) + mg (a + 1) * t; } else for (int k = a; k < e && k < 1024; ++k) m = std::max (m, std::sqrt (re_[k] * re_[k] + im_[k] * im_[k])); const float d = 20 * std::log10 (m / 512 + 1e-6f); smo[i] += (d - smo[i]) * (d > smo[i] ? .7f : .25f); q.push_back (dx + dw * i / 200); q.push_back (Yd (smo[i])); } curve (q, opCol (2), 2, dy + dh - 20);
        }
    }
public: float webSr = 48000; private:
    static void fft (float* a, float* b, int n) { for (int i = 1, j = 0; i < n; ++i) { int bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { std::swap (a[i], a[j]); std::swap (b[i], b[j]); } } for (int len = 2; len <= n; len <<= 1) { const float an = -TAU / len; for (int i = 0; i < n; i += len) for (int k = 0; k < len / 2; ++k) { const float c = std::cos (an * k), s = std::sin (an * k); const int u = i + k, v = u + len / 2; const float x = a[v] * c - b[v] * s, y = a[v] * s + b[v] * c; a[v] = a[u] - x; b[v] = b[u] - y; a[u] += x; b[u] += y; } } }

    void envPts (float x, float y, float w, float h, const int* id, Col c)   // id: delay, attack, decay, break, slope, sustain, release, curve (or -1)
    {
        auto v = [&] (int k, float d) { return id[k] >= 0 ? p[id[k]] : d; }; auto L = [&] (float t) { return .02f + t * t; }; const bool two = id[3] >= 0; const float dl = id[0] >= 0 ? L (v (0, 0)) - .02f : 0, a = L (v (1, 0)), d = L (v (2, 0)), s = two ? L (v (4, 0)) : 0, r = L (v (6, 0)), hold = .3f, tot = dl + a + d + s + hold + r, su = v (5, 0), br = two ? v (3, 0) : su, k = v (7, .5f) * 8; const float x0 = x + 6, ww = w - 12, y0 = y + h - 6, hh = h - 14; const float sc = ww / std::max (1.6f, tot); std::vector<float> q; float t0 = 0;
        auto seg = [&] (float T_, float f, float to, float kk) { for (int i = 0; i <= 14; ++i) { const float u = i / 14.f; q.push_back (x0 + (t0 + T_ * u) * sc); q.push_back (y0 - hh * (f + (to - f) * Env::shape (u, kk))); } t0 += T_; };
        disp (x, y, w, h); if (dl > 0) seg (dl, 0, 0, 0); seg (a, 0, 1, 1.2f); const float pA = t0; seg (d, 1, br, k); const float pD = t0; if (two) seg (s, br, su, k); const float pS = t0; seg (hold, su, su, 0); const float pH = t0; seg (r, su, 0, std::max (k, 1.f)); const float pR = t0; curve (q, c, 2, y0);
        auto dot = [&] (int n, float t, float lev, int ix, int iy, bool rel) { const float X = x0 + t * sc, Y = y0 - hh * lev; const Rect rc { X - 9, Y - 9, 18, 18 }; const int aid = 81000 + id[1] * 8 + n; if (g) g->circle (X, Y, over (rc) || act == aid ? 6.f : 4.5f, T().disp, T().text, 2); if (pressed && over (rc) && ! act) { snap(); act = aid; if (ix >= 0) host.begin (ix); if (iy >= 0) host.begin (iy); } if (act == aid) { if (ix >= 0) put (ix, p[ix] + ddx / 150 * (rel ? 1.f : 1.f)); if (iy >= 0) put (iy, p[iy] - ddy / hh); if (released) { if (ix >= 0) host.end (ix); if (iy >= 0) host.end (iy); } } tip (rc, "Envelope point", "Drag it. Sideways is time, up and down is level."); };
        dot (0, pA, 1, id[1], -1, false); dot (1, pD, br, id[2], two ? id[3] : id[5], false); if (two) dot (2, pS, su, id[4], id[5], false); dot (3, pR, 0, id[6], -1, true); (void) pH;
    }
    void detail (float x, float y, float w, float h)
    {
        const int i = sel; const Col c = opCol (i); panel (x, y, w, h, "Operator " + std::to_string (i + 1), c); const int m = (int) p[op (i, oMode)]; segs (op (i, oMode), x + 10, y + 32, w - 20, 22, 3, c);
        static const char* A[9] = { "Depth", "Ring", "Cutoff", "Cutoff", "Fold", "Ring Time", "Rate", "Drive", "Position" }; static const char* B_[9] = { "Soften", "Shape", "Resonance", "Resonance", "Offset", "Bright", "Bits", "Low End", "Feedback" };
        const float kw = 62; float ky = y + 112; auto K = [&] (int q, int id, const char* l) { knob (id, x + 11 + q * kw, ky, kw - 2, c, l); };
        K (0, op (i, oA), A[m]); K (1, op (i, oB), B_[m]); if (m >= 2) K (2, op (i, oMix), "Own Wave"); else K (2, route (i, i), "Feedback"); K (3, op (i, oBend), "Bend"); ky += 76; K (0, op (i, oFine), "Fine"); K (1, op (i, oDet), "Detune"); K (2, op (i, oPan), "Pan"); if (p[op (i, oFixed)] > .5f) K (3, op (i, oHz), "Hertz"); else K (3, op (i, oCoarse), "Ratio");
        ky += 78; txt ("Envelope", x + 12, ky - 1, 100, 16, -1, 15, T().title, true); toggle (op (i, oLoop), { x + w - 62, ky - 3, 52, 20 }, "Loop", c); ky += 21; const int id[8] = { op (i, oDly), op (i, oAtt), op (i, oDec), op (i, oBrk), op (i, oSlp), op (i, oSus), op (i, oRel), op (i, oCrv) }; envPts (x + 10, ky, w - 20, 122, id, c); ky += 128;
        K (0, id[1], "Attack"); K (1, id[2], "Decay"); K (2, id[3], "Break"); K (3, id[4], "Slope"); ky += 76; K (0, id[5], "Sustain"); K (1, id[6], "Release"); K (2, id[7], "Curve"); K (3, id[0], "Delay"); ky += 76; const float bw = (w - 26) / 2; 
        auto bar = [&] (int pid, float bx, const char* l) { const Rect r { bx, ky + 1, bw, 20 }; const auto& f = table()[(size_t) pid]; const float n = (p[pid] - f.mn) / (f.mx - f.mn), z = f.mn < 0 ? .5f : 0; box (r.x, r.y, r.w, r.h, 4, T().disp, T().line); box (r.x + 1 + (r.w - 2) * std::min (z, n), r.y + 1, (r.w - 2) * std::fabs (n - z), r.h - 2, 3, al (c, .4f)); txt (l, r.x + 6, r.y, 60, r.h, -1, 12.5f, T().text); txt (format (pid, p[pid]), r.x, r.y, r.w - 6, r.h, 1, 12.5f, T().text); hfader (pid, r); }; bar (op (i, oVel), x + 10, "Velocity"); bar (op (i, oKey), x + 16 + bw, "Key scale"); 
    }

    float filtDb (float hz) const
    {
        const float fc = cutHz (p[P_FCUT]), r = p[P_FRES], w = hz / fc; const int t = (int) p[P_FTYPE]; auto two = [&] (float k, int m) { const float a = 1 - w * w, b = k * w, d = a * a + b * b; float n = 1; if (m == 1) n = k * k * w * w; else if (m == 2) n = w * w * w * w; else if (m == 3) n = a * a; else if (m == 4) { const float e = (k + (2 - k) * 1.5f) * w; n = a * a + e * e; } return 10 * std::log10 (n / std::max (d, 1e-5f) + 1e-9f); };
        const float k = 2 * (1 - r * .985f); if (t == 2) { const float q = r * 4.1f, a = 1 - w * w, re_ = a * a - 4 * w * w + q, im_ = 4 * w * a; return 20 * std::log10 ((1 + q * .45f) / std::max (1e-3f, std::sqrt (re_ * re_ + im_ * im_)) + 1e-6f); } if (t == 0) return two (k, 0); if (t == 1) return two (1.85f, 0) + two (k * .75f + .01f, 0); if (t == 3) return two (std::max (.05f, 2 - r * 2.12f), 0) + 3; if (t == 4) return two (k, 1); if (t == 5) return two (k, 2); if (t == 6) return two (1.85f, 2) + two (k * .75f + .01f, 2); return two (k, t == 7 ? 3 : 4);
    }
    void grid (float dx, float dy, float dw, float dh, float top, float bot, std::initializer_list<int> dbs) { for (int hz : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }) { const float X = dx + dw * std::log10 (hz / 20.f) / 3; line (X, dy, X, dy + dh - 15, al (T().line, .5f)); txt (hz >= 1000 ? std::to_string (hz / 1000) + "k" : std::to_string (hz), X - 15, dy + dh - 14, 30, 12, 0, 11, 0xffffa600); } for (int d : dbs) { const float Y = dy + (dh - 16) * (top - d) / (top - bot); line (dx, Y, dx + dw, Y, al (T().line, .5f)); txt (std::to_string (d) + " dB", dx + 4, Y - 13, 50, 12, -1, 11, 0xff6cc9f5); } }

    void pgShape()
    {
        const float y1 = 66, h1 = 334, y2 = 408, h2 = 318; const Col fc = opCol (4); panel (44, y1, 500, h1, "Filter", fc);
        toggle (P_FON, { 110, y1 + 6, 46, 22 }, p[P_FON] > .5f ? "On" : "Off", fc); segs (P_FTYPE, 164, y1 + 6, 372, 22, 9, fc);
        const float dx = 52, dy = y1 + 36, dw = 484, dh = 206; disp (dx, dy, dw, dh); grid (dx, dy, dw, dh, 24, -48, { 12, 0, -12, -24, -36 }); std::vector<float> q; for (int i = 0; i <= 160; ++i) { const float d = filtDb (20 * std::pow (1000.f, i / 160.f)); q.push_back (dx + dw * i / 160); q.push_back (dy + (dh - 16) * clampf ((24 - d) / 72, 0, 1)); } curve (q, p[P_FON] > .5f ? fc : T().dim, 2.2f, dy + dh - 16);
        if (live.voices > 0 && p[P_FON] > .5f) { const float X = dx + dw * clampf (live.cut, 0, 1); line (X, dy + 2, X, dy + dh - 17, al (T().text, .55f), 1.5f); } dyn.push_back ({ dx, dy, dw, dh });
        const Rect fr { dx, dy, dw, dh }; tip (fr, "Filter curve", "Drag sideways for cutoff, up and down for resonance. The thin line shows where the cutoff is right now while you play."); if (pressed && over (fr) && ! act) { snap(); act = 81900; host.begin (P_FCUT); host.begin (P_FRES); if (p[P_FON] < .5f) put (P_FON, 1); } if (act == 81900) { put (P_FCUT, p[P_FCUT] + ddx / dw); put (P_FRES, p[P_FRES] - ddy / 160); if (released) { host.end (P_FCUT); host.end (P_FRES); } }
        const int fk[8] = { P_FCUT, P_FRES, P_FDRV, P_FENV, P_L2C, P_FKEY, P_FVEL, -1 }; const char* fn[7] = { "Cutoff", "Resonance", "Drive", "Envelope", "LFO 2", "Key", "Velocity" }; for (int i = 0; i < 7; ++i) knob (fk[i], 56 + i * 68, y1 + 252, 66, fc, fn[i], 42);
        static const char* en[3] = { "Filter envelope", "Pitch envelope", "Mod envelope" };
        for (int e = 0; e < 3; ++e)
        {
            const float x = 552 + e * 248, w = e == 2 ? 242.f : 240.f; const Col c = opCol (e == 0 ? 4 : e == 1 ? 1 : 2); panel (x, y1, w, h1, en[e], c); toggle (eg (e, eLoop), { x + w - 58, y1 + 6, 48, 20 }, "Loop", c); const int id[8] = { -1, eg (e, eA), eg (e, eD), -1, -1, eg (e, eS), eg (e, eR), -1 }; envPts (x + 8, y1 + 36, w - 16, 206, id, c);
            const bool pe = e == 1; const float kw = (w - 12) / (pe ? 5 : 4); int k = 0; for (auto z : { std::pair<int, const char*> { eg (e, eA), "Attack" }, { eg (e, eD), "Decay" }, { eg (e, eS), "Sustain" }, { eg (e, eR), "Release" } }) knob (z.first, x + 6 + kw * k++, y1 + 252, kw - 2, c, z.second, pe ? 34.f : 42.f); if (pe) knob (P_PENV, x + 6 + kw * 4, y1 + 252, kw - 2, opCol (3), "Depth", 34);
        }
        for (int l = 0; l < 3; ++l)
        {
            const float x = 44 + l * 266, w = 258; const Col c = opCol (l == 0 ? 0 : l == 1 ? 3 : 5); panel (x, y2, w, h2, "LFO " + std::to_string (l + 1), c); segs (lfo (l, lMode), x + 90, y2 + 6, w - 100, 20, 3, c);
            disp (x + 8, y2 + 34, w - 16, 104); std::vector<float> v; const int shp = (int) p[lfo (l, lShape)]; static const float rn[6] = { .3f, -.7f, .9f, -.2f, .6f, -.9f }; for (int i = 0; i <= 160; ++i) { const float t = i / 80.f; int k = (int) t; float f = t - k; if (shp == 5 || shp == 6) { k = (int) (t * 2.49f); f = t * 2.49f - k; } v.push_back (x + 12 + (w - 24) * i / 160); v.push_back (y2 + 86 - 42 * lfoS (shp, f, rn[k % 6], rn[(k + 1) % 6])); } line (x + 8, y2 + 86, x + w - 8, y2 + 86, al (T().line, .7f)); curve (v, c, 2);
            { const float Y = y2 + 86 - 42 * clampf (live.lfo[l], -1, 1); if (live.voices > 0 && g) g->circle (x + w - 16, Y, 4.5f, c, T().text, 1.5f); dyn.push_back ({ x + w - 24, y2 + 34, 18, 104 }); }
            segs (lfo (l, lShape), x + 8, y2 + 144, w - 16, 21, 4, c); const float ky = y2 + 200; toggle (lfo (l, lSync), { x + 10, ky + 12, 58, 24 }, "Tempo", c); if (p[lfo (l, lSync)] > .5f) menu (lfo (l, lDiv), { x + 10, ky + 42, 58, 24 }, c, 13); else txt ("free run", x + 10, ky + 42, 58, 24, 0, 12.5f, T().dim);
            knob (lfo (l, lRate), x + 74, ky, 58, p[lfo (l, lSync)] > .5f ? T().dim : c, "Rate", 44); knob (lfo (l, lFade), x + 134, ky, 58, c, "Fade In", 44); if (l == 0) knob (P_L1P, x + 194, ky, 58, opCol (1), "To Pitch", 44); if (l == 1) knob (P_L2C, x + 194, ky, 58, opCol (4), "To Cutoff", 44); if (l == 2) { txt ("Route it", x + 194, ky + 18, 58, 16, 0, 13, T().dim); txt ("on MATRIX", x + 194, ky + 34, 58, 16, 0, 13, T().dim); };
        }
        const float x = 842, w = 450; const Col c = opCol (0); panel (x, y2, w, h2, "Voice", c); segs (P_VMODE, x + 80, y2 + 6, 190, 22, 3, c); segs (P_PHASE, x + 278, y2 + 6, 164, 22, 3, c);
        disp (x + 8, y2 + 36, w - 16, 74); { const int u = (int) p[P_UNI]; for (int i = 0; i < u; ++i) { const float n = u == 1 ? 0 : 2.f * i / (u - 1) - 1, d = p[P_UDET] * p[P_UDET] * 90 * n; const float X = x + w / 2 + (w / 2 - 40) * n * p[P_USPR]; if (g) { g->circle (X, y2 + 72 - d * .3f, 9, al (c, .35f), c, 2); } } txt ("L", x + 14, y2 + 64, 14, 16, 0, 13, c); txt ("R", x + w - 28, y2 + 64, 14, 16, 0, 13, c); txt ("unison: left to right is stereo, height is tuning", x + 12, y2 + 92, w - 24, 14, 0, 12, T().title); }
        const float ky = y2 + 118; const int a[6] = { P_UNI, P_UDET, P_USPR, P_DRIFT, P_VEL, P_OCT }; const char* an[6] = { "Unison", "Detune", "Spread", "Drift", "Velocity", "Octave" }; for (int i = 0; i < 6; ++i) knob (a[i], x + 8 + i * 72, ky, 70, c, an[i], 42);
        knob (P_GLIDE, x + 8, ky + 88, 70, opCol (1), "Glide", 42); knob (P_BEND, x + 80, ky + 88, 70, opCol (1), "Bend Range", 42); knob (P_TUNE, x + 152, ky + 88, 70, opCol (1), "Tune", 42); knob (P_TRIM, x + 224, ky + 88, 70, opCol (1), "Sound Trim", 42); segs (P_GLEG, x + 304, ky + 102, 138, 24, 2, opCol (1)); txt ("Voices", x + 304, ky + 132, 60, 24, -1, 13, T().dim); menu (P_POLY, { x + 364, ky + 132, 78, 24 });
    }
    static float lfoS (int sh, float x, float a, float b) { switch (sh) { case 0: return std::sin (TAU * x); case 1: return 1 - 4 * std::fabs (x - .5f); case 2: return 2 * x - 1; case 3: return 1 - 2 * x; case 4: return x < .5f ? 1.f : -1.f; case 5: return a; case 6: { const float t = x * x * (3 - 2 * x); return a + (b - a) * t; } default: return x < .02f ? x * 50 : std::exp (-6 * (x - .02f)); } }

    void pgMatrix()
    {
        const float y = 66; panel (44, y, 700, 660, "Modulation"); const char* hd[5] = { "Source", "Via (optional)", "Target", "Amount", "" }; const float hx[4] = { 82, 226, 370, 522 }; for (int i = 0; i < 4; ++i) txt (hd[i], hx[i], y + 30, 140, 16, -1, 14, opCol (1));
        for (int s = 0; s < SLOTS; ++s)
        {
            const float ry = y + 50 + s * 50; const bool on = p[mat (s, 0)] > 0 && p[mat (s, 2)] > 0; const Col c = on ? opCol (s % 6) : T().dim; box (52, ry, 684, 44, 6, on ? mixc (T().panel, c, .08f) : T().sub, on ? al (c, .7f) : T().line); txt (std::to_string (s + 1), 54, ry, 26, 44, 0, 16, c, true); menu (mat (s, 0), { 82, ry + 9, 138, 26 }, on ? c : 0); menu (mat (s, 1), { 226, ry + 9, 138, 26 }); menu (mat (s, 2), { 370, ry + 9, 142, 26 }, on ? c : 0);
            const Rect r { 522, ry + 12, 164, 20 }; const float n = p[mat (s, 3)] * .5f + .5f; box (r.x, r.y, r.w, r.h, 4, T().disp, T().line); box (r.x + 1 + (r.w - 2) * std::min (.5f, n), r.y + 1, (r.w - 2) * std::fabs (n - .5f), r.h - 2, 2, al (c, .55f)); line (r.x + r.w / 2, r.y, r.x + r.w / 2, r.y + r.h, T().dim); txt (format (mat (s, 3), p[mat (s, 3)]), r.x, r.y, r.w, r.h, 0, 13, T().text, true); hfader (mat (s, 3), r);
            if (btn ({ 692, ry + 10, 36, 24 }, "Clear", false, "Empty this slot.", 0, 12)) { snap(); put (mat (s, 0), 0); put (mat (s, 1), 0); put (mat (s, 2), 0); put (mat (s, 3), 0); }
        }
        const float x = 752, w = 540; panel (x, y, w, 430, "Cables as numbers"); txt ("from row into column, drag up or down", x + 200, y + 7, w - 214, 18, 1, 13, T().dim); const float cx = x + 62, cy = y + 56, cw = 66, chh = 58; txt ("from", x + 14, cy - 22, 44, 16, 0, 13, T().dim);
        for (int j = 0; j < 7; ++j) txt (j < 6 ? "into " + std::to_string (j + 1) : "OUT", cx + j * cw, cy - 22, cw - 4, 16, 0, 14, j < 6 ? opCol (j) : T().title, true);
        for (int i = 0; i < 6; ++i) { if (g) g->circle (x + 36, cy + i * chh + 27, 16, opCol (i), 0, 0); txt (std::to_string (i + 1), x + 20, cy + i * chh + 11, 32, 32, 0, 19, 0xff101018, true); for (int j = 0; j < 7; ++j) { const int id = j < 6 ? route (i, j) : op (i, oOut); const Rect r { cx + j * cw, cy + i * chh, cw - 4, chh - 4 }; const float v = p[id]; box (r.x, r.y, r.w, r.h, 5, T().disp, over (r) || act == id + 1 ? T().text : i == j ? al (opCol (i), .5f) : T().line); box (r.x + 2, r.y + 2 + (r.h - 4) * (1 - v), r.w - 4, (r.h - 4) * v, 4, al (opCol (i), .5f)); txt (v > .001f ? std::to_string ((int) std::lround (v * 100)) : i == j ? "fb" : "", r.x, r.y, r.w, r.h, 0, v > .001f ? 17.f : 13.f, v > .001f ? T().text : T().dim, v > .001f); ctl (id, r, 140); } }
        panel (x, y + 438, w, 222, "Macros", opCol (4)); for (int m = 0; m < 4; ++m) { knob (P_MACRO + m, x + 14 + m * 130, y + 470, 124, opCol (4), ("Macro " + std::to_string (m + 1)).c_str(), 64); std::string u; int n = 0; for (int s = 0; s < SLOTS; ++s) if ((int) p[mat (s, 0)] == sMacro + m && p[mat (s, 2)] > 0) { if (n++) u += ", "; u += table()[(size_t) mat (s, 2)].ch[(size_t) p[mat (s, 2)]]; } txt (u.empty() ? "not used yet" : u, x + 14 + m * 130, y + 578, 124, 18, 0, 13, u.empty() ? T().dim : T().text); if (btn ({ x + 26 + m * 130, y + 606, 100, 28 }, "Add target", false, "Puts this macro into the next free slot.", 0, 13)) { for (int s = 0; s < SLOTS; ++s) if (p[mat (s, 0)] == 0) { snap(); put (mat (s, 0), (float) (sMacro + m)); put (mat (s, 2), dFM); put (mat (s, 3), .5f); break; } } }
    }

    void bars (int kind, float x, float y, float w, float h, Col c)   // 1 pitch, 2 velocity, 3 length, 4 lane
    {
        disp (x, y, w, h); const float cw = w / STEPS; const int len = (int) p[P_SLEN]; const Rect all { x, y, w, h }; if (kind == 1) for (int o = -24; o <= 24; o += 12) { const float Y = y + h * (.5f - o / 50.f); line (x, Y, x + w, Y, al (T().line, o ? .5f : 1)); }
        for (int s = 0; s < STEPS; ++s) { const int id = kind == 4 ? lane (laneTab, s) : step (s, kind); const auto& f = table()[(size_t) id]; const float n = (p[id] - f.mn) / (f.mx - f.mn), X = x + s * cw + 3; const bool on = s < len && (kind == 4 || p[step (s, 0)] > .5f), now = live.step == s; const Col k = on ? c : T().dim; if (kind == 1) { const float Y = y + h * (.5f - p[id] / 50); box (X, Y - 5, cw - 6, 10, 3, k); if (p[id] != 0) box (X + cw / 2 - 5, std::min (Y, y + h / 2), 4, std::fabs (Y - y - h / 2), 0, al (k, .35f)); txt (p[id] == 0 ? "0" : format (id, p[id]), X, p[id] >= 0 ? Y - 20 : Y + 6, cw - 6, 13, 0, 12, on ? T().text : T().dim); } else { box (X, y + 3 + (h - 6) * (1 - n), cw - 6, std::max (2.f, (h - 6) * n), 3, al (k, on ? .55f : .25f), k); txt (format (id, p[id]), X, y + h - 17, cw - 6, 13, 0, 12, T().text); } if (now) box (X - 2, y + 1, cw - 2, h - 2, 4, al (T().text, .10f)); tipP (id, { X, y, cw - 6, h }); }
        const int aid = 82000 + kind; if (pressed && over (all) && ! act) { snap(); act = aid; } if (act == aid && (pressed || down)) { const int s = std::min (STEPS - 1, std::max (0, (int) ((mx - x) / cw))); const int id = kind == 4 ? lane (laneTab, s) : step (s, kind); const auto& f = table()[(size_t) id]; if (dbl) put (id, f.def); else if (kind == 1) put (id, std::round ((.5f - (my - y) / h) * 50)); else put (id, f.mn + clampf (1 - (my - y - 3) / (h - 6), 0, 1) * (f.mx - f.mn)); }
        dyn.push_back (all);
    }
    void pgSteps()
    {
        const float y = 66; const Col a = opCol (0), c = opCol (2), l = opCol (4); panel (44, y, 610, 112, "Arpeggiator", a); toggle (P_ARP, { 146, y + 6, 46, 22 }, p[P_ARP] > .5f ? "On" : "Off", a); toggle (P_LATCH, { 198, y + 6, 56, 22 }, "Latch", a); segs (P_AMODE, 54, y + 40, 420, 26, 6, a); knob (P_AOCT, 500, y + 30, 70, a, "Octaves", 42); txt (p[P_ARP] > .5f && p[P_SEQ] > .5f ? "The arp picks the notes, the sequencer sets the rhythm." : "Turn on the sequencer too and the arp follows its rhythm.", 54, y + 76, 430, 18, -1, 13, T().dim);
        panel (662, y, 630, 112, "Sequencer", c); toggle (P_SEQ, { 756, y + 6, 46, 22 }, p[P_SEQ] > .5f ? "On" : "Off", c); segs (P_SMODE, 672, y + 40, 330, 26, 5, c); txt ("Step", 672, y + 76, 34, 24, -1, 13, T().dim); menu (P_ARATE, { 708, y + 76, 74, 24 }, c); const char* tb[3] = { "Reset", "Shift <", "Shift >" }; for (int i = 0; i < 3; ++i) if (btn ({ 792.f + i * 72, y + 76, 66, 24 }, tb[i], false, i ? "Moves the whole pattern one step." : "Clears the pattern.", 0, 13)) { snap(); float o[STEPS][4]; for (int s = 0; s < STEPS; ++s) for (int k = 0; k < 4; ++k) o[s][k] = p[step (s, k)]; const int n = (int) p[P_SLEN]; for (int s = 0; s < STEPS; ++s) for (int k = 0; k < 4; ++k) if (i == 0) put (step (s, k), table()[(size_t) step (s, k)].def); else if (s < n) put (step (s, k), o[(s + (i == 1 ? 1 : n - 1)) % n][k]); }
        knob (P_SLEN, 1016, y + 30, 66, c, "Steps", 42); knob (P_AGATE, 1084, y + 30, 66, c, "Gate", 42); knob (P_SWING, 1152, y + 30, 66, c, "Swing", 42); knob (P_GDEC, 1220, y + 30, 66, a, "Decay", 42);
        const float py_ = y + 120; panel (44, py_, 1248, 540, ""); const float gx = 140, gw = 1142, cw = gw / STEPS; auto lab = [&] (const char* t, float yy, float hh, Col k) { txt (t, 54, yy, 80, hh, -1, 15, k, true); };
        lab ("Steps", py_ + 10, 34, c); for (int s = 0; s < STEPS; ++s) { const Rect r { gx + s * cw + 3, py_ + 10, cw - 6, 34 }; const bool on = p[step (s, 0)] > .5f, in = s < (int) p[P_SLEN]; box (r.x, r.y, r.w, r.h, 5, on && in ? c : T().sub, live.step == s ? T().text : s % 4 == 0 ? T().dim : T().line, live.step == s ? 2.5f : 1); txt (std::to_string (s + 1), r.x, r.y, r.w, r.h, 0, 15, on && in ? 0xff101018 : T().dim, true); tipP (step (s, 0), r); if (pressed && over (r) && ! act) { snap(); act = 82010; paint = ! on; } if (act == 82010 && down && r.has (mx, my) && on != paint) put (step (s, 0), paint ? 1.f : 0.f); } dyn.push_back ({ gx, py_ + 8, gw, 38 });
        lab ("Pitch", py_ + 52, 170, opCol (1)); bars (1, gx, py_ + 52, gw, 170, opCol (1)); lab ("Velocity", py_ + 230, 76, opCol (3)); bars (2, gx, py_ + 230, gw, 76, opCol (3)); lab ("Length", py_ + 314, 60, opCol (5)); bars (3, gx, py_ + 314, gw, 60, opCol (5));
        lab ("Motion", py_ + 382, 18, l); for (int i = 0; i < LANES; ++i) if (btn ({ 54.f + (i % 2) * 40, py_ + 402.f + (i / 2) * 26, 37, 23 }, std::to_string (i + 1), laneTab == i, "Four motion lanes. Choose what each one moves on the MATRIX page.", l)) laneTab = i; knob (P_LSMOOTH + laneTab, 58, py_ + 458, 68, l, "Smooth", 40); bars (4, gx, py_ + 382, gw, 148, l);
    }
    bool paint = false;

    float eqDb (float hz) const { float s = 0; for (int b = 0; b < 4; ++b) if (p[eqp (b, 0)] > .5f) { pawphet::fxd::BQ q[2]; const int n = pawphet::fxd::eqCoefs ((int) p[eqp (b, 1)], std::min (20000.0, (double) cutHz (p[eqp (b, 2)])), p[eqp (b, 4)], p[eqp (b, 3)], 48000, q); s += (float) pawphet::fxd::eqSecDb (q, n, hz, 48000); } return s; }
    void gr (float x, float y, float w, float h, float db, const char* n, Col c) { box (x, y, w, h, 3, T().disp, T().line); box (x + 1, y + 1, (w - 2) * clampf (db / 18, 0, 1), h - 2, 2, al (c, .7f)); char b[24]; std::snprintf (b, 24, "%s  %s%.1f dB", n, db > .05f ? "-" : "", db > .05f ? db : 0.f); txt (b, x + 6, y, w - 8, h, -1, 12, T().text); dyn.push_back ({ x, y, w, h }); }
    void pgFx()
    {
        const float y1 = 66, h1 = 326, y2 = 400, h2 = 326; Col c = opCol (3); panel (44, y1, 262, h1, "Drive", c); disp (52, y1 + 34, 246, 190);
        { std::vector<float> q; const double d = p[fx (xDrive)], t = p[fx (xTrans)], f = p[fx (xFuzz)], mk = pawphet::fxd::purrMakeup (d, t, f, .5); const float mixv = p[fx (xDrvMix)]; line (56, y1 + 220, 294, y1 + 38, al (T().line, .9f)); for (int i = 0; i <= 100; ++i) { const float x = i / 50.f - 1; const float w = d + t + f > .001 ? (float) (pawphet::fxd::purrShaper (x * 1.5, d, t, f) * mk / 1.5) : x; const float o = x * (1 - mixv) + w * mixv; q.push_back (56 + 238.f * i / 100); q.push_back (y1 + 129 - clampf (o, -1.05f, 1.05f) * 86); } curve (q, c, 2.4f); txt ("in", 56, y1 + 206, 230, 14, 1, 12, 0xffffa600); txt ("out", 58, y1 + 37, 60, 14, -1, 12, 0xff6cc9f5); }
        const char* dn[4] = { "Drive", "Transistor", "Fuzz", "Mix" }; for (int i = 0; i < 4; ++i) knob (fx (xDrive + i), 50 + i * 62, y1 + 236, 62, c, dn[i], 44);
        c = opCol (1); panel (314, y1, 520, h1, "Equalizer", c); const float dx = 322, dy = y1 + 34, dw = 504, dh = 190; disp (dx, dy, dw, dh); grid (dx, dy, dw, dh, 20, -20, { 12, 0, -12 }); std::vector<float> q; for (int i = 0; i <= 160; ++i) { q.push_back (dx + dw * i / 160); q.push_back (dy + (dh - 16) * clampf ((20 - eqDb (20 * std::pow (1000.f, i / 160.f))) / 40, 0, 1)); } curve (q, c, 2.2f, dy + (dh - 16) / 2);
        for (int b = 0; b < 4; ++b) { const bool on = p[eqp (b, 0)] > .5f; const float X = dx + dw * p[eqp (b, 2)], Y = dy + (dh - 16) * (20 - p[eqp (b, 3)]) / 40; const Col k = opCol (b == 0 ? 0 : b == 1 ? 4 : b == 2 ? 3 : 5); const Rect r { X - 12, Y - 12, 24, 24 }; if (g) g->circle (X, Y, eqSel == b ? 11.f : 9.f, on ? k : T().sub, eqSel == b ? T().text : k, 2); txt (std::to_string (b + 1), X - 10, Y - 10, 20, 20, 0, 13, on ? 0xff101018 : T().dim, true); tip (r, "EQ band " + std::to_string (b + 1), "Drag to move it. Double click switches it on or off. Wheel changes Q."); if (over (r) && whl != 0) put (eqp (b, 4), p[eqp (b, 4)] * (1 + whl * .1f)); if (pressed && over (r) && ! act) { snap(); act = 83000 + b; eqSel = b; if (dbl) put (eqp (b, 0), on ? 0.f : 1.f); } if (act == 83000 + b && (ddx != 0 || ddy != 0)) { put (eqp (b, 0), 1); put (eqp (b, 2), p[eqp (b, 2)] + ddx / dw); put (eqp (b, 3), p[eqp (b, 3)] - ddy / (dh - 16) * 40); } }
        for (int b = 0; b < 4; ++b) if (btn ({ 324.f + b * 30, y1 + 252, 27, 26 }, std::to_string (b + 1), eqSel == b, "Choose the band for the knobs.", c)) eqSel = b; toggle (eqp (eqSel, 0), { 324, y1 + 284, 117, 24 }, p[eqp (eqSel, 0)] > .5f ? "Band on" : "Band off", c); menu (eqp (eqSel, 1), { 456, y1 + 266, 104, 26 }, c); knob (eqp (eqSel, 2), 572, y1 + 236, 80, c, "Frequency", 44); knob (eqp (eqSel, 3), 656, y1 + 236, 80, c, "Gain", 44); knob (eqp (eqSel, 4), 740, y1 + 236, 80, c, "Q", 44);
        c = opCol (0); panel (842, y1, 170, h1, "Chorus", c); disp (850, y1 + 34, 154, 190); { const float rate = .1f * std::pow (30.f, p[fx (xChoRate)]), dep = p[fx (xChoDepth)]; for (int v = 0; v < 4; ++v) { std::vector<float> z; for (int i = 0; i <= 60; ++i) { z.push_back (854 + 146.f * i / 60); z.push_back (y1 + 129 + 70 * dep * std::sin (TAU * (i / 60.f * rate * 1.3f + v * .25f))); } curve (z, al (v % 2 ? opCol (1) : c, .25f + .75f * p[fx (xChoMix)]), 2); } } knob (fx (xChoRate), 846, y1 + 236, 54, c, "Rate", 44); knob (fx (xChoDepth), 900, y1 + 236, 54, c, "Depth", 44); knob (fx (xChoMix), 954, y1 + 236, 54, c, "Mix", 44);
        c = opCol (5); panel (1020, y1, 272, h1, "Squeeze", c); gr (1030, y1 + 36, 252, 20, live.opGR, "Opto", opCol (5)); for (int b = 0; b < 4; ++b) { static const char* bn[4] = { "Low", "Low mid", "High mid", "High" }; gr (1030, y1 + 62 + b * 24.f, 252, 20, live.dmGR[b], bn[b], opCol (4)); }
        const int sk[6] = { fx (xOpPr), fx (xOpGn), fx (xOpMix), fx (xDmAmt), fx (xDmMix), fx (xOtt) }; const char* sn[6] = { "Opto Squeeze", "Opto Gain", "Opto Mix", "Multiband", "MB Mix", "Upward" }; for (int i = 0; i < 6; ++i) knob (sk[i], 1026 + (i % 3) * 88, y1 + 160 + (i / 3) * 82, 84, i < 3 ? c : opCol (4), sn[i], 42);
        c = opCol (4); panel (44, y2, 594, h2, "Delay", c); segs (fx (xDlyType), 120, y2 + 6, 330, 22, 5, c); menu (fx (xDlyDiv), { 540, y2 + 6, 88, 22 }, c); txt ("Time", 500, y2 + 6, 36, 22, 1, 13, T().dim); disp (52, y2 + 36, 578, 156);
        { static const float dv[9] = { .25f, .5f, .75f, 1, 1.5f, 2, 4, 8, 16 }; const float bt = dv[(int) p[fx (xDlyDiv)]], fb = .9f * p[fx (xDlyFb)], span = std::max (4.f, bt * 6); for (int b = 0; b <= (int) span && span <= 32; ++b) { const float X = 60 + 562 * b / span; line (X, y2 + 38, X, y2 + 176, al (T().line, .6f)); if (b % 2 == 0 && span < 20) txt (std::to_string (b), X - 10, y2 + 177, 20, 13, 0, 11, 0xffffa600); } float a = 1; for (int i = 0; i < 40; ++i) { const float X = 60 + 562 * i * bt / span; if (X > 620 || a < .02f) break; const Col k = i == 0 ? T().text : p[fx (xDlyType)] == 2 ? (i % 2 ? opCol (1) : opCol (3)) : c; const float hh = 130 * a; box (X - 3, y2 + 174 - hh, 6, hh, 2, al (k, i ? .35f + .65f * std::sqrt (p[fx (xDlyMix)]) : 1)); a = i == 0 ? std::max (.04f, p[fx (xDlyMix)]) : a * fb; } txt ("beats", 560, y2 + 177, 64, 13, 1, 11, 0xffffa600); }
        const int dk[8] = { xDlyFb, xDlyTone, xDlyWide, xDlyMod, xDlyDuck, xDlyShim, xDlyShift, xDlyMix }; const char* dnn[8] = { "Repeat", "Tone", "Width", "Mod", "Duck", "Shimmer", "Pitch", "Mix" }; for (int i = 0; i < 8; ++i) knob (fx (dk[i]), 50 + i * 73, y2 + 220, 70, i == 7 ? opCol (0) : c, dnn[i], 50);
        c = opCol (2); panel (646, y2, 646, h2, "Reverb", c); segs (fx (xRevType), 730, y2 + 6, 420, 22, 6, c); disp (654, y2 + 36, 630, 156);
        { const float de = p[fx (xRevDecay)], t60 = .3f + 9.7f * de * de, pre = p[fx (xRevPre)] / 1000, span = std::max (2.f, std::min (10.f, t60 * 1.1f + pre)); for (int s = 0; s <= (int) span; ++s) { const float X = 662 + 614 * s / span; line (X, y2 + 38, X, y2 + 176, al (T().line, .6f)); txt (std::to_string (s) + " s", X + 2, y2 + 177, 30, 13, -1, 11, 0xffffa600); } std::vector<float> hi, lo; for (int i = 0; i <= 120; ++i) { const float t = span * i / 120, X = 662 + 614.f * i / 120; const float a = t < pre ? 0 : std::pow (10.f, -3 * (t - pre) / t60), b = t < pre ? 0 : std::pow (10.f, -3 * (t - pre) / (t60 * (.25f + .7f * (p[fx (xRevDamp)] - .5f) * 2))); const float m = .15f + .85f * std::sqrt (p[fx (xRevMix)]); hi.push_back (X); hi.push_back (y2 + 174 - 128 * std::sqrt (a) * m); lo.push_back (X); lo.push_back (y2 + 174 - 128 * std::sqrt (b) * m); } curve (hi, c, 2, y2 + 174); curve (lo, opCol (1), 1.6f); txt ("lows", 1200, y2 + 40, 78, 13, 1, 12, c); txt ("highs", 1200, y2 + 54, 78, 13, 1, 12, opCol (1)); }
        const int rk[9] = { xRevSize, xRevDecay, xRevPre, xRevDamp, xRevMod, xRevShim, xRevHp, xRevLp, xRevMix }; const char* rn[9] = { "Size", "Decay", "Pre Delay", "Damp", "Mod", "Shimmer", "Low Cut", "High Cut", "Mix" }; for (int i = 0; i < 9; ++i) knob (fx (rk[i]), 650 + i * 71, y2 + 220, 69, i == 8 ? opCol (0) : c, rn[i], 50);
    }

    bool isFav (const std::string& n) const { return std::find (favs.begin(), favs.end(), n) != favs.end(); }
    void pgSounds()
    {
        static const std::vector<std::string> cats = { "All", "Favourites", "Yours", "Keys", "Bells", "Bass", "Lead", "Pluck", "Pad", "Brass", "Sequence", "Drum", "FX", "Init" }; panel (44, 66, 150, 660, "Browse"); for (int i = 0; i < (int) cats.size(); ++i) { int n = 0; for (int id : order()) n += inCat (id, cats[(size_t) i]); const Rect r { 54, 100 + i * 38.f, 130, 32 }; if (btn (r, cats[(size_t) i] + "  " + std::to_string (n), catSel == i, {}, opCol (i % 6))) { catSel = i; soundPage = 0; } }
        std::vector<int> l; for (int id : order()) if (inCat (id, cats[(size_t) catSel])) l.push_back (id); const int per = 64, pages = std::max (1, ((int) l.size() + per - 1) / per); soundPage = std::min (soundPage, pages - 1); panel (202, 66, 800, 660, cats[(size_t) catSel] + " sounds");
        if (pages > 1) { if (btn ({ 890, 72, 28, 22 }, "<", false)) soundPage = std::max (0, soundPage - 1); txt (std::to_string (soundPage + 1) + " / " + std::to_string (pages), 920, 72, 44, 22, 0, 14, T().text); if (btn ({ 966, 72, 28, 22 }, ">", false)) soundPage = std::min (pages - 1, soundPage + 1); }
        if (l.empty()) txt (catSel == 1 ? "No favourites yet. Click the dot beside a sound to add it." : "Nothing here yet. Press Save at the top to keep your own sounds.", 202, 340, 800, 30, 0, 17, T().dim);
        for (int k = 0; k < per; ++k) { const int at = soundPage * per + k; if (at >= (int) l.size()) break; const Preset* q = get (l[(size_t) at]); const Rect r { 212 + (k / 16) * 196.f, 102 + (k % 16) * 38.5f, 190, 34 }; const bool on = cur == l[(size_t) at]; const Rect f { r.x + r.w - 26, r.y, 26, r.h }; box (r.x, r.y, r.w, r.h, 5, on ? T().sel : over (r) ? mixc (T().sub, T().line, .5f) : T().sub, on ? T().selLine : T().line); txt (q->name, r.x + 10, r.y, r.w - 38, r.h, -1, 15.5f, T().text, on); if (g) g->circle (f.x + 13, f.y + 17, 5, isFav (q->name) ? opCol (5) : 0, isFav (q->name) ? opCol (5) : T().dim, 1.5f); tip (r, q->name + "  (" + q->cat + ")", q->tip); if (pressed && over (r) && ! act) { act = 90004; if (f.has (mx, my)) { auto z = std::find (favs.begin(), favs.end(), q->name); if (z == favs.end()) favs.push_back (q->name); else favs.erase (z); store(); } else load (l[(size_t) at]); } }
        const float x = 1010, w = 282; panel (x, 66, w, 660, "This sound"); const Preset* q = get (cur); txt (curName, x + 12, 100, w - 24, 30, -1, 23, T().text, true); txt (q ? q->cat : "", x + 12, 130, w - 24, 18, -1, 15, opCol (0)); if (q) wrap (q->tip, x + 12, 154, w - 24, 15, 17, T().dim); disp (x + 12, 214, w - 24, 110); if (g) { refreshPreview(); wave (pmix, x + 16, 216, w - 32, 106, opCol (0), 1); }
        float y = 340; const float bw = (w - 30) / 2; if (btn ({ x + 12, y, bw, 32 }, "Save as", false, "Keep it under your own name.")) { dialog = 2; focus = 1; edit = curName; } if (btn ({ x + 18 + bw, y, bw, 32 }, "Start over", false, "Loads the plain starting sound.")) load ((int) presets().size() - 1); y += 40;
        if (btn ({ x + 12, y, bw, 32 }, "Export sound", false, "Writes this sound to a small text file you can share.")) host.exportText (curName, "sound " + curName + "\t" + (q ? q->cat : std::string ("Lead")) + "\t" + toText (p) + "\n"); if (btn ({ x + 18 + bw, y, bw, 32 }, "Export mine", false, "Writes all your own sounds to one file.")) { std::string s; for (auto& u : user) s += "sound " + u.name + "\t" + u.cat + "\t" + u.text + "\n"; if (s.empty()) say ("You have no own sounds yet"); else host.exportText ("My Meowdulator sounds", s); } y += 40;
        if (btn ({ x + 12, y, bw, 32 }, "Import", false, "Reads one or many sounds from a file. They are added, nothing is replaced.")) host.askImport(); if (cur >= 1000 && btn ({ x + 18 + bw, y, bw, 32 }, "Delete", false, "Removes this sound of yours.", opCol (3))) dialog = 6;
        y += 52; txt ("Make a variation", x + 12, y, w - 24, 20, -1, 16, T().title, true); y += 26; if (btn ({ x + 12, y, w - 24, 34 }, "Roll the dice", false, "Uses the choices from the Dice window.", opCol (3))) roll(); if (btn ({ x + 12, y + 40, w - 24, 28 }, "Dice choices", false)) dialog = 3;
    }
    bool inCat (int id, const std::string& c) const { const Preset* q = get (id); if (! q) return false; if (c == "All") return true; if (c == "Favourites") return isFav (q->name); if (c == "Yours") return id >= 1000; return q->cat == c; }
    void wrap (const std::string& s, float x, float y, float w, float sz, float lh, Col c) { std::string l; const int mxc = (int) (w / (sz * .40f)); size_t a = 0; while (a <= s.size()) { size_t e = s.find (' ', a); if (e == std::string::npos) e = s.size(); const std::string wd = s.substr (a, e - a); if ((int) (l.size() + wd.size() + 1) > mxc) { txt (l, x, y, w, lh, -1, sz, c); y += lh; l.clear(); } l += (l.empty() ? "" : " ") + wd; a = e + 1; } if (! l.empty()) txt (l, x, y, w, lh, -1, sz, c); }
    int lines (const std::string& s, float w, float sz) const { const int mxc = (int) (w / (sz * .40f)); int n = 1, k = 0; size_t a = 0; while (a <= s.size()) { size_t e = s.find (' ', a); if (e == std::string::npos) e = s.size(); const int l = (int) (e - a); if (k + l + 1 > mxc) { ++n; k = 0; } k += l + 1; a = e + 1; } return n; }

    void roll()
    {
        snap(); Rng r; seed = seed * 1664525u + 1013904223u + (uint32_t) (time * 1000); r.s = seed | 1; for (int i = 0; i < 5; ++i) r.uni(); const float a = diceAmt; auto nud = [&] (int i, float k = 1) { const auto& f = table()[(size_t) i]; put (i, p[i] + r.bi() * a * k * (f.mx - f.mn)); };
        if (diceWhat[0]) for (int i = 0; i < OPS; ++i) { if (r.uni() < a) put (op (i, oWave), r.uni() < .5f ? 0.f : std::floor (r.uni() * 15)); if (r.uni() < a * .6f) put (op (i, oMode), std::floor (r.uni() * 9)); nud (op (i, oA), .7f); nud (op (i, oB), .5f); nud (op (i, oLevel), .6f); if (r.uni() < a) put (op (i, oBend), r.uni() * .6f); }
        if (diceWhat[1]) for (int i = 0; i < OPS; ++i) if (r.uni() < a) { static const float R[12] = { 0, 1, 1, 1, 2, 2, 3, 4, 5, 6, 7, 9 }; put (op (i, oCoarse), p[op (i, oOut)] > .01f ? R[(int) (r.uni() * 6)] : R[(int) (r.uni() * 12)]); if (r.uni() < a * .3f) put (op (i, oFine), r.uni() < .5f ? 0.f : r.uni()); }
        if (diceWhat[2]) { if (r.uni() < a) { float R[36], o[6]; algoRoutes ((int) (r.uni() * 40) % 40, R, o); for (int i = 0; i < 36; ++i) put (P_ROUTE + i, R[i] * (.4f + .6f * r.uni())); for (int i = 0; i < 6; ++i) put (op (i, oOut), o[i]); } else for (int i = 0; i < 36; ++i) if (p[P_ROUTE + i] > .001f) put (P_ROUTE + i, clampf (p[P_ROUTE + i] + r.bi() * a, .05f, 1)); }
        if (diceWhat[3]) { for (int i = 0; i < OPS; ++i) for (int k : { oAtt, oDec, oBrk, oSlp, oSus, oRel }) nud (op (i, k), k == oAtt ? .35f : .6f); for (int e = 0; e < 3; ++e) for (int k = eA; k <= eR; ++k) nud (eg (e, k), .6f); }
        if (diceWhat[4]) { put (P_FON, 1); nud (P_FCUT, .7f); nud (P_FRES, .6f); nud (P_FENV, .4f); if (r.uni() < a) put (P_FTYPE, std::floor (r.uni() * 9)); for (int l = 0; l < 3; ++l) { nud (lfo (l, lRate), .6f); if (r.uni() < a) put (lfo (l, lShape), std::floor (r.uni() * 8)); } }
        if (diceWhat[5]) for (int k : { xDrive, xTrans, xChoMix, xDlyMix, xDlyFb, xRevMix, xRevDecay }) nud (fx (k), .5f);
        float best = 0; int bi = 0; for (int i = 0; i < OPS; ++i) { const float v = p[op (i, oOut)] * p[op (i, oLevel)] * p[op (i, oOn)]; if (v > best) { best = v; bi = i; } } if (best < .3f) { put (op (bi, oOut), 1); put (op (bi, oLevel), .8f); put (op (bi, oOn), 1); }   // always something to hear
        put (P_TRIM, std::min (p[P_TRIM], 3.f)); say ("New roll. Undo brings the old sound back.");
    }
    bool modal (float w, float h, const std::string& t, Rect& r) { box (CH, 0, W - 2 * CH, H, 0, al (0xff000000, .55f)); r = { W / 2 - w / 2, H / 2 - h / 2 - 20, w, h }; box (r.x, r.y, w, h, 10, T().panel, T().selLine, 1.5f); txt (t, r.x + 18, r.y + 12, w - 100, 26, -1, 21, T().title, true); if (btn ({ r.x + w - 74, r.y + 12, 60, 26 }, "Close", false) || (pressed && ! r.has (mx, my) && ! act && ! popup.on)) { dialog = 0; focus = 0; act = 90005; return false; } return true; }
    void dialogs()
    {
        Rect r;
        if (dialog == 1) { if (! modal (560, 400, "Settings", r)) return; float y = r.y + 56; auto row = [&] (const char* t) { txt (t, r.x + 20, y, 170, 28, -1, 16, T().text); }; row ("Look"); for (int i = 0; i < 3; ++i) if (btn ({ r.x + 190 + i * 118.f, y, 112, 28 }, themes()[i].name, th == i)) { th = i; store(); } y += 44; row ("Info bubbles"); if (btn ({ r.x + 190, y, 112, 28 }, tips ? "On" : "Off", tips)) { tips = ! tips; store(); } y += 44; row ("Quality"); segs (P_QUAL, r.x + 190, y, 230, 28, 2); y += 44; row ("Voices"); segs (P_POLY, r.x + 190, y, 230, 28, 4); y += 44; row ("Window"); if (btn ({ r.x + 190, y, 230, 28 }, "Back to 100%  (now " + std::to_string (zoomPct) + "%)", false)) host.resetSize(); y += 44; row ("Stuck note?"); if (btn ({ r.x + 190, y, 112, 28 }, "Stop all", false)) { host.panic(); for (bool& b : lit) b = false; } y += 52; if (btn ({ r.x + 20, y, 170, 32 }, "Guide", false)) dialog = 5; if (btn ({ r.x + 200, y, 170, 32 }, "About and support", false)) dialog = 4; }
        else if (dialog == 2)
        {
            if (! modal (520, 250, "Save sound", r)) return; const Rect f { r.x + 20, r.y + 56, 480, 40 }; box (f.x, f.y, f.w, f.h, 6, T().disp, focus ? T().selLine : T().line, 1.5f); txt (edit + (focus ? "|" : ""), f.x + 12, f.y, f.w - 24, f.h, -1, 20, T().text, true); if (pressed && over (f)) { focus = 1; act = 90006; }
            static const char* cs[10] = { "Lead", "Bass", "Pluck", "Pad", "Keys", "Bells", "Brass", "Sequence", "Drum", "FX" }; for (int i = 0; i < 10; ++i) if (btn ({ r.x + 20 + (i % 5) * 97.f, r.y + 108 + (i / 5) * 32.f, 92, 27 }, cs[i], saveCat == i)) saveCat = i;
            int same = -1; for (int i = 0; i < (int) user.size(); ++i) if (user[(size_t) i].name == edit) same = i; const bool ok = ! edit.empty() && edit.find_first_not_of (' ') != std::string::npos; auto keep = [&] (bool over_) { if (! ok) { say ("Give it a name first"); return; } Preset q { edit, cs[saveCat], "Your sound.", toText (p) }; if (over_ && same >= 0) { user[(size_t) same] = q; cur = 1000 + same; } else { std::string n = edit; int k = 2; auto has = [&] (const std::string& s) { for (auto& u : user) if (u.name == s) return true; return false; }; while (has (n)) n = edit + " " + std::to_string (k++); q.name = n; user.push_back (q); cur = 1000 + (int) user.size() - 1; } curName = q.name; edited = false; store(); dialog = 0; focus = 0; say ("Saved"); };
            if (same >= 0) { txt ("You already have a sound with this name.", r.x + 20, r.y + 176, 480, 20, -1, 14, opCol (4)); if (btn ({ r.x + 20, r.y + 204, 180, 32 }, "Replace it", false, {}, opCol (3))) keep (true); if (btn ({ r.x + 210, r.y + 204, 180, 32 }, "Keep both", true) || enter) keep (false); } else if (btn ({ r.x + 20, r.y + 196, 180, 34 }, "Save", ok) || enter) keep (false);
        }
        else if (dialog == 3) { if (! modal (520, 270, "Dice", r)) return; static const char* wn[6] = { "Waves and modes", "Ratios", "Cables", "Envelopes", "Filter and LFO", "FX" }; txt ("What may change", r.x + 20, r.y + 50, 300, 20, -1, 15, T().dim); for (int i = 0; i < 6; ++i) if (btn ({ r.x + 20 + (i % 3) * 162.f, r.y + 74 + (i / 3) * 36.f, 156, 30 }, wn[i], diceWhat[i])) diceWhat[i] = ! diceWhat[i]; txt ("How much", r.x + 20, r.y + 154, 90, 24, -1, 15, T().dim); const Rect s { r.x + 110, r.y + 154, 390, 24 }; box (s.x, s.y, s.w, s.h, 5, T().disp, T().line); box (s.x + 2, s.y + 2, (s.w - 4) * diceAmt, s.h - 4, 4, al (opCol (3), .6f)); txt (std::to_string ((int) (diceAmt * 100)) + "%", s.x, s.y, s.w, s.h, 0, 14, T().text, true); if (pressed && over (s) && ! act) act = 84000; if (act == 84000) diceAmt = clampf ((mx - s.x) / s.w, .02f, 1); if (btn ({ r.x + 20, r.y + 204, 200, 42 }, "Roll", true, {}, opCol (3), 18)) roll(); if (btn ({ r.x + 230, r.y + 204, 120, 42 }, "Undo", false)) undo (-1); }
        else if (dialog == 4) { if (! modal (600, 330, "About and support", r)) return; cat (r.x + 22, r.y + 54, .16f); txt ("Meowdulator 0.1", r.x + 120, r.y + 56, 400, 30, -1, 25, T().text, true); txt ("Made by Studio 87", r.x + 120, r.y + 86, 400, 20, -1, 16, T().title); float y = r.y + 136; for (const char* l : { "Free and open source (AGPL-3.0). It collects nothing and never goes online.", "Your sounds are kept on your own computer, in the Studio 87 / Meowdulator folder.", "To remove it, use the uninstaller. Your sounds stay unless you choose to delete them.", "Lettering: Barlow Condensed (SIL Open Font License)." }) { txt (l, r.x + 22, y, 560, 20, -1, 15.5f, T().text); y += 25; } if (btn ({ r.x + 22, r.y + 268, 220, 36 }, "Support on Ko-fi", false, {}, opCol (3))) host.openLink(); }
        else if (dialog == 5) { if (! modal (760, 500, "Guide", r)) return; float y = r.y + 54; const char* t[] = { "Start", "Pick a sound, then turn FM Amount, Attack and Decay at the bottom. Those three change almost everything.", "Operators", "Each lane is one tone generator. An operator that goes to OUT is heard. One that feeds another changes its colour instead.", "Patch map", "Drag from one circle to another to connect them. Drag the number on a cable for depth, double click it to remove. Loops work.", "Modes", "FM is the classic. Ring, Filter, Filter FM, Fold, Comb, Crush, Drive and Phaser process whatever you patch in.", "Knobs", "Drag up or down, hold Shift for fine moves, double click to reset, or use the wheel.", "Steps", "Hold a note or a chord. The sequencer moves it, the motion lanes move anything you choose on MATRIX.", "Keyboard", "On a computer: A to ' plays notes, Z and X change octave. Ctrl Z is undo.", "Window", "Resize from any side or corner. Double click the wood to go back to 100%." }; for (int i = 0; i < 16; i += 2) { txt (t[i], r.x + 22, y, 110, 20, -1, 16, opCol (i / 2 % 6), true); wrap (t[i + 1], r.x + 130, y + 1, 600, 15.5f, 19, T().text); y += 54; } }
        else if (dialog == 6) { if (! modal (440, 160, "Delete this sound?", r)) return; txt (curName + " will be gone for good.", r.x + 20, r.y + 50, 400, 24, -1, 16, T().text); if (btn ({ r.x + 20, r.y + 96, 160, 36 }, "Delete it", false, {}, opCol (3)) && cur >= 1000 && cur - 1000 < (int) user.size()) { user.erase (user.begin() + (cur - 1000)); store(); cur = -1; edited = true; dialog = 0; } if (btn ({ r.x + 190, r.y + 96, 160, 36 }, "Keep it", true)) dialog = 0; }
    }
    void doPopup()
    {
        auto& q = popup; box (q.r.x + 3, q.r.y + 4, q.r.w, q.r.h, 7, al (0xff000000, .45f)); box (q.r.x, q.r.y, q.r.w, q.r.h, 7, T().panel, T().selLine); const int rows = (int) std::ceil ((float) q.it.size() / q.cols); const float cw = (q.r.w - 8) / q.cols; int hit = -1;
        for (int i = 0; i < (int) q.it.size(); ++i) { const Rect r { q.r.x + 4 + (i / rows) * cw, q.r.y + 4 + (i % rows) * 22.f, cw, 22 }; const bool o = r.has (mx, my); if (o) hit = i; if (o || i == q.curI) box (r.x, r.y, r.w, r.h, 4, o ? T().sel : T().sub); txt (q.it[(size_t) i], r.x + 8, r.y, r.w - 12, r.h, -1, 14.5f, i == q.curI ? T().text : o ? T().text : T().dim, i == q.curI); }
        if (pressed && act != 90001 && act != 90000) { q.on = false; act = 90007; if (hit >= 0) { auto cb = q.cb; cb (hit); } }
    }
    void bubble()
    {
        const float w = 300; const int n = lines (hoverTip, w - 24, 15); const float h = 40 + n * 18; float x = clampf (hoverR.x + hoverR.w / 2 - w / 2, CH + 6, W - CH - w - 6), y = hoverR.y + hoverR.h + 8; if (y + h > H - 6) y = std::max (6.f, hoverR.y - h - 8); if (hoverR.h > 300) y = clampf (my + 18, 6, H - h - 6);
        box (x + 3, y + 4, w, h, 8, al (0xff000000, .5f)); box (x, y, w, h, 8, mixc (T().panel, 0xff000000, .35f), T().selLine); txt (hoverHead, x + 12, y + 6, w - 24, 22, -1, 16, T().title, true); wrap (hoverTip, x + 12, y + 29, w - 24, 15, 18, T().text);
    }
};
}
