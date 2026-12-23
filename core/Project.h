// What belongs to a project and is not a knob: sixteen scenes (whole sounds to switch between) and eight melodies of the user's own. Kept as text, checked when read.
#pragma once
#include "Params.h"
#include "Riffs.h"
namespace meowd
{
constexpr int SCENES = 16, MELS = 8, MELN = 256, MEL0 = 24;   // own melodies start at MEL0 in the Melody list
struct Project
{
    struct Scene { std::string name, text; }; Scene sc[SCENES]; std::vector<Riff> mel[MELS];
    static std::string clean (const std::string& n) { std::string o; for (char c : n) if (c >= 32 && c < 127 && o.size() < 40) o += c; return o; }
    static std::string melText (const std::vector<Riff>& m) { std::string s; char b[64]; for (auto& r : m) { std::snprintf (b, 64, "%.4g,%.4g,%d,%.2g;", r.at, r.len, r.n, r.v); s += b; } return s; }
    static std::vector<Riff> melFrom (const char* s)
    {
        std::vector<Riff> m; while (*s && m.size() < (size_t) MELN) { Riff r; char* e; r.at = std::strtof (s, &e); if (*e != ',') break; r.len = std::strtof (e + 1, &e); if (*e != ',') break; r.n = (int) std::strtol (e + 1, &e, 10); if (*e != ',') break; r.v = std::strtof (e + 1, &e); if (*e != ';') break; s = e + 1;
            if (std::isfinite (r.at) && std::isfinite (r.len) && std::isfinite (r.v) && r.at >= 0 && r.at < 16 && r.len > .01f && r.len <= 16 && r.n >= 0 && r.n < 128) { r.v = std::min (1.f, std::max (.05f, r.v)); m.push_back (r); } }
        return m;
    }
    bool line (const std::string& l)
    {
        const bool s = l.rfind ("scene ", 0) == 0, m = l.rfind ("mel ", 0) == 0; if (! s && ! m) return false; const size_t t = l.find ('\t'); const int k = std::atoi (l.c_str() + (s ? 6 : 4)); if (t == std::string::npos || k < 0 || k >= (s ? SCENES : MELS)) return true;
        if (m) mel[k] = melFrom (l.c_str() + t + 1); else { const size_t u = l.find ('\t', t + 1); if (u != std::string::npos && l.size() - u < 60000) sc[k] = { clean (l.substr (t + 1, u - t - 1)), l.substr (u + 1) }; }
        return true;
    }
    std::string text() const { std::string s; for (int i = 0; i < SCENES; ++i) if (! sc[i].text.empty()) s += "scene " + std::to_string (i) + "\t" + sc[i].name + "\t" + sc[i].text + "\n"; for (int i = 0; i < MELS; ++i) if (! mel[i].empty()) s += "mel " + std::to_string (i) + "\t" + melText (mel[i]) + "\n"; return s; }
    void read (const std::string& t) { *this = Project(); size_t a = 0; while (a < t.size()) { size_t e = t.find ('\n', a); if (e == std::string::npos) e = t.size(); line (t.substr (a, e - a)); a = e + 1; } }
};
}
