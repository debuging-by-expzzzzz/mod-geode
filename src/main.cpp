#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {

constexpr int TAG_Z = 777;
constexpr float CELL = 30.f;
constexpr float PI = 3.14159265f;
using Cells = std::set<std::pair<int,int>>;

// ───────────── палитры (цветовые каналы) ─────────────

struct Chan { int id; ccColor3B c; float op; bool blend; };
struct Pal  { ccColor3B bg, block, accent; };

std::vector<Chan> chansFor(int idx) {
    std::vector<Chan> v;
    auto base = [&](ccColor3B bg, ccColor3B gr, ccColor3B ln, ccColor3B ob) {
        v.push_back({1000, bg, 1.f, false});
        v.push_back({1001, gr, 1.f, false});
        v.push_back({1009, gr, 1.f, false});
        v.push_back({1002, ln, 1.f, false});
        v.push_back({1004, ob, 1.f, false});
    };
    switch (idx) {
        default:
        case 0: // MODERN
            base({232,250,252}, {34,43,70}, {255,255,255}, {34,43,70});
            v.push_back({101, {74,88,128}, 1.f, false});
            v.push_back({102, {176,132,255}, 1.f, false});
            v.push_back({103, {26,33,56}, 1.f, false});
            v.push_back({104, {255,255,255}, 1.f, false});
            v.push_back({105, {222,208,252}, 1.f, false});   // бледно-сиреневый диск
            v.push_back({106, {196,236,244}, 1.f, false});   // бледно-голубой диск
            break;
        case 1: // GLOW
            base({20,8,48}, {12,5,32}, {0,229,255}, {70,40,150});
            v.push_back({101, {255,255,255}, 1.f, false});
            v.push_back({102, {0,220,255}, 0.10f, true});
            v.push_back({104, {0,220,255}, 0.22f, true});
            v.push_back({105, {0,220,255}, 0.45f, true});
            v.push_back({106, {255,60,200}, 0.12f, true});
            v.push_back({107, {255,60,200}, 0.28f, true});
            v.push_back({108, {255,60,200}, 0.55f, true});
            v.push_back({110, {170,130,255}, 0.30f, true});
            v.push_back({111, {170,130,255}, 0.18f, true});
            v.push_back({112, {170,130,255}, 0.08f, true});
            v.push_back({113, {200,180,255}, 0.07f, true});
            v.push_back({114, {255,255,255}, 0.25f, true});
            break;
        case 2: // MINIMALISM
            base({250,250,250}, {236,236,238}, {205,205,208}, {176,176,180});
            v.push_back({101, {150,150,155}, 1.f, false});
            v.push_back({102, {226,226,230}, 1.f, false});
            v.push_back({103, {238,238,240}, 1.f, false});
            break;
        case 3: // MINIMAL + GLOW
            base({12,12,14}, {18,18,20}, {200,225,255}, {64,64,74});
            v.push_back({101, {255,255,255}, 1.f, false});
            v.push_back({102, {120,200,255}, 0.12f, true});
            v.push_back({104, {120,200,255}, 0.28f, true});
            v.push_back({114, {255,255,255}, 0.22f, true});
            break;
    }
    return v;
}

Pal palFor(int idx) {
    switch (idx) {
        default:
        case 0: return {{232,250,252}, {34,43,70}, {176,132,255}};
        case 1: return {{20,8,48}, {70,40,150}, {0,229,255}};
        case 2: return {{250,250,250}, {176,176,180}, {150,150,155}};
        case 3: return {{12,12,14}, {64,64,74}, {120,200,255}};
    }
}

// ───────────── случайность (детерминированная) ─────────────

uint32_t hsh(uint32_t a, uint32_t b) {
    uint32_t h = a * 374761393u + b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
float rnd(int a, int b) { return (hsh((uint32_t)a, (uint32_t)b) & 0xFFFF) / 65535.f; }

// ───────────── рисование ─────────────

struct Ctx {
    LevelEditorLayer* lel;
    int count = 0;
    int cap = 12000; // защита от лагов

    // x,y — центр; w,h — размер в юнитах; rot — градусы по часовой; back — на задний план
    void rect(float x, float y, float w, float h, int ch, float rot = 0.f, bool back = false) {
        if (count >= cap) return;
        auto obj = lel->createObject(1, ccp(x, y), false);
        if (!obj) return;
        count++;
        obj->updateCustomScaleX(w / CELL);
        obj->updateCustomScaleY(h / CELL);
        if (rot != 0.f) obj->setRotation(rot);
        obj->m_zOrder = TAG_Z;
        if (back) obj->m_zLayer = ZLayer::B4;
        obj->m_isNoTouch = true;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = ch;
    }

    // заливка круга горизонтальными полосками
    void disc(float x, float y, float r, int ch) {
        float h = std::max(3.f, r / 7.f);
        for (float yy = -r + h / 2.f; yy < r; yy += h) {
            float w = 2.f * std::sqrt(std::max(0.f, r * r - yy * yy));
            if (w < 1.f) continue;
            rect(x, y + yy, w, h + 0.6f, ch, 0.f, true);
        }
    }

    // кольцо из тонких отрезков
    void ring(float x, float y, float r, float t, int ch) {
        int n = std::clamp((int)std::ceil(r / 3.f), 12, 48);
        float seg = 2.f * PI * r / n + 1.5f;
        for (int i = 0; i < n; i++) {
            float a = 2.f * PI * i / n;
            float deg = a * 180.f / PI;
            rect(x + r * std::cos(a), y + r * std::sin(a), seg, t, ch, -(deg + 90.f), true);
        }
    }

    // круг из частиц: маленькие ромбики разного размера
    void dots(float x, float y, float r, int n, float size, int ch, float phase, int seed) {
        for (int i = 0; i < n; i++) {
            float a = phase + 2.f * PI * i / n;
            float s = size * (0.55f + 0.9f * rnd(i, seed));
            rect(x + r * std::cos(a), y + r * std::sin(a), s, s, ch, 45.f, true);
        }
    }

    // светящийся шар из трёх слоёв
    void orb(float x, float y, float r, int c1, int c2, int c3) {
        disc(x, y, r, c1);
        disc(x, y, r * 0.68f, c2);
        disc(x, y, r * 0.36f, c3);
    }
};

std::vector<std::array<int,3>> mergeRuns(std::vector<std::pair<int,int>> pts) {
    std::sort(pts.begin(), pts.end());
    std::vector<std::array<int,3>> runs;
    for (auto& p : pts) {
        if (!runs.empty()) {
            auto& r = runs.back();
            if (r[0] == p.first && r[1] + r[2] == p.second) { r[2]++; continue; }
        }
        runs.push_back({p.first, p.second, 1});
    }
    return runs;
}

std::vector<std::array<int,3>> edgeRuns(Cells const& cells, int dx, int dy, bool horiz) {
    std::vector<std::pair<int,int>> pts;
    for (auto& c : cells) {
        if (cells.count({c.first + dx, c.second + dy})) continue;
        pts.push_back(horiz ? std::make_pair(c.second, c.first) : std::make_pair(c.first, c.second));
    }
    return mergeRuns(pts);
}

// mask: 1=верх 2=низ 4=лево 8=право; inset > 0 внутрь, < 0 наружу
void outline(Ctx& c, Cells const& cells, float t, int ch, int mask, float inset = 0.f, bool back = false) {
    struct D { int bit, dx, dy; bool h; };
    static const D ds[4] = { {1,0,1,true}, {2,0,-1,true}, {4,-1,0,false}, {8,1,0,false} };
    for (auto& d : ds) {
        if (!(mask & d.bit)) continue;
