#pragma once
#include <Geode/Geode.hpp>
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
            v.push_back({105, {222,208,252}, 1.f, false});
            v.push_back({106, {196,236,244}, 1.f, false});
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

} // namespace
