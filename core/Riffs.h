// Little riffs of our own for the Play button. They never change the sound that is loaded.
#pragma once
#include <vector>
namespace meowd
{
struct Riff { float at, len; int n; float v; };
struct RiffSet { const char* name; std::vector<Riff> n; };
inline const std::vector<RiffSet>& riffs()   // 16 beats each
{
    static const std::vector<RiffSet> all = []
    {
        std::vector<RiffSet> v; auto lead = [] (std::initializer_list<Riff> l) { std::vector<Riff> r; for (auto x : l) { x.v = .82f; r.push_back (x); } return r; };
        auto hits = [] (std::initializer_list<float> at, float len, std::initializer_list<std::initializer_list<int>> ch, float vel = .82f) { std::vector<Riff> r; int b = 0; for (auto& c : ch) { for (float a : at) for (int n : c) r.push_back ({ b * 4 + a, len, n, vel }); ++b; } return r; };
        auto seq = [] (float st, float len, std::initializer_list<int> l, int accent = 4) { std::vector<Riff> r; int i = 0; for (int n : l) { if (n > 0) r.push_back ({ i * st, len, n, i % accent == 0 ? .95f : .72f }); ++i; } return r; };
        v.push_back ({ "Anthem lead", lead ({ {0,.7f,69,0},{.75f,.7f,72,0},{1.5f,.45f,76,0},{2,.7f,74,0},{2.75f,.7f,72,0},{3.5f,.45f,69,0},{4,.7f,77,0},{4.75f,.7f,76,0},{5.5f,.45f,72,0},{6,1.4f,69,0},{7.5f,.45f,71,0},{8,.7f,72,0},{8.75f,.7f,79,0},{9.5f,.45f,76,0},{10,.7f,74,0},{10.75f,.7f,72,0},{11.5f,.45f,76,0},{12,.7f,74,0},{12.75f,.7f,71,0},{13.5f,.45f,67,0},{14,.9f,71,0},{15,.9f,74,0} }) });
        { auto r = hits ({ 0, .75f, 1.5f }, .4f, { { 57, 60, 64 }, { 57, 60, 65 }, { 55, 60, 64 }, { 55, 59, 62 } }); auto q = hits ({ 2.5f }, .9f, { { 57, 60, 64 }, { 57, 60, 65 }, { 55, 60, 64 }, { 55, 59, 62 } }); r.insert (r.end(), q.begin(), q.end()); v.push_back ({ "Rave chords", r }); }
        { std::vector<Riff> r; static const int root[4] = { 33, 29, 36, 31 }; for (int i = 1; i < 32; i += 2) r.push_back ({ i * .5f, .42f, root[i / 8] + (i % 8 == 7 ? 12 : 0), .82f }); v.push_back ({ "Offbeat bass", r }); }
        v.push_back ({ "Long chords", hits ({ 0 }, 3.8f, { { 57, 64, 72 }, { 53, 65, 69 }, { 48, 64, 67 }, { 55, 62, 71 } }) });
        v.push_back ({ "One held note", lead ({ {0,7.9f,57,0},{8,7.9f,53,0} }) });
        { std::vector<Riff> r; for (int i = 0; i < 16; ++i) r.push_back ({ (float) i, .8f, 36, .82f }); v.push_back ({ "Four on the floor", r }); }
        { std::vector<Riff> r; static const int ch[4][4] = { { 57, 60, 64, 69 }, { 53, 57, 60, 65 }, { 48, 55, 60, 64 }, { 55, 59, 62, 67 } }, pt[16] = { 0, 1, 2, 3, 1, 2, 3, 2, 0, 1, 2, 3, 2, 3, 1, 2 }; for (int i = 0; i < 64; ++i) r.push_back ({ i * .25f, .2f, ch[i / 16][pt[i % 16]] + 12, i % 4 == 0 ? .92f : .68f }); v.push_back ({ "Trance arp", r }); }
        v.push_back ({ "Hardstyle melody", lead ({ {0,.72f,73,0},{.75f,.72f,73,0},{1.5f,.48f,76,0},{2,.95f,78,0},{3,.48f,76,0},{3.5f,.48f,73,0},{4,.72f,69,0},{4.75f,.72f,69,0},{5.5f,.48f,73,0},{6,.95f,76,0},{7,.48f,73,0},{7.5f,.48f,71,0},{8,.72f,71,0},{8.75f,.72f,71,0},{9.5f,.48f,76,0},{10,.95f,80,0},{11,.48f,78,0},{11.5f,.48f,76,0},{12,.72f,75,0},{12.75f,.72f,76,0},{13.5f,.48f,78,0},{14,1.9f,75,0} }) });
        { auto a = hits ({ 0, .5f, 1.25f, 2, 2.75f, 3.5f }, .3f, { { 60, 64, 67, 72 }, { 59, 62, 67, 71 }, { 60, 64, 69, 72 }, { 60, 65, 69, 72 } }, .88f); v.push_back ({ "Happy hardcore stabs", a }); }
        v.push_back ({ "Acid line", seq (.25f, .24f, { 33, 33, 45, 33, 0, 36, 33, 48, 33, 0, 45, 33, 31, 33, 43, 0, 33, 33, 45, 33, 0, 36, 33, 48, 40, 0, 45, 36, 31, 43, 31, 29, 33, 33, 45, 33, 0, 36, 33, 48, 33, 0, 45, 33, 31, 33, 43, 0, 29, 29, 41, 29, 0, 31, 31, 43, 31, 43, 31, 45, 32, 44, 32, 0 }) });
        { std::vector<Riff> r; static const int root[4] = { 33, 33, 29, 31 }; for (int b = 0; b < 16; ++b) for (int k = 1; k < 4; ++k) r.push_back ({ b + k * .25f, .22f, root[b / 4], k == 2 ? .95f : .75f }); v.push_back ({ "Gallop bass", r }); }
        v.push_back ({ "Music box", lead ({ {0,1.4f,76,0},{0,1.9f,57,0},{1.5f,.45f,79,0},{2,1.9f,81,0},{4,1.4f,79,0},{4,1.9f,53,0},{5.5f,.45f,76,0},{6,1.9f,72,0},{8,1.4f,74,0},{8,1.9f,48,0},{9.5f,.45f,76,0},{10,1.9f,79,0},{12,.95f,78,0},{12,1.9f,50,0},{13,.95f,74,0},{14,1.9f,71,0} }) });
        { std::vector<Riff> r; static const int ch[4][3] = { { 57, 64, 72 }, { 60, 64, 67 }, { 55, 62, 71 }, { 53, 60, 69 } }, g[16] = { 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1 }; for (int i = 0; i < 64; ++i) if (g[i % 16]) for (int n : ch[i / 16]) r.push_back ({ i * .25f, .16f, n, .8f }); v.push_back ({ "Trance gate chords", r }); }
        v.push_back ({ "Low drops", lead ({ {0,2.8f,33,0},{3,.9f,36,0},{4,2.8f,29,0},{7,.45f,31,0},{7.5f,.45f,32,0},{8,2.8f,33,0},{11,.9f,40,0},{12,1.9f,28,0},{14,1.9f,31,0} }) });
        v.push_back ({ "One low note", lead ({ {0,7.9f,33,0},{8,7.9f,36,0} }) });
        return v;
    }();
    return all;
}
}
