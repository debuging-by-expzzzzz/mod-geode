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
        for (auto& r : edgeRuns(cells, d.dx, d.dy, d.h)) {
            float len = (float)r[2];
            float mid = r[1] * CELL + len * CELL / 2.f;
            float off = (CELL / 2.f - t / 2.f - inset) * (float)(d.h ? d.dy : d.dx);
            float edge = r[0] * CELL + CELL / 2.f + off;
            if (d.h) c.rect(mid, edge, len * CELL, t, ch, 0.f, back);
            else     c.rect(edge, mid, t, len * CELL, ch, 0.f, back);
        }
    }
}

bool has(Cells const& cells, int x, int y) { return cells.count({x, y}) > 0; }

void sparks(Ctx& c, Cells const& cells, float size, float halo) {
    for (auto& p : cells) {
        if ((p.first * 31 + p.second * 17) & 1) continue;
        bool t = !has(cells, p.first, p.second + 1), b = !has(cells, p.first, p.second - 1);
        bool l = !has(cells, p.first - 1, p.second), r = !has(cells, p.first + 1, p.second);
        auto at = [&](bool right, bool top) {
            float x = p.first * CELL + (right ? CELL - 2.f : 2.f);
            float y = p.second * CELL + (top ? CELL - 2.f : 2.f);
            c.rect(x, y, halo, halo, 114, 45.f);
            c.rect(x, y, size, size, 101, 45.f);
        };
        if (t && r) at(true, true);
        if (t && l) at(false, true);
        if (b && r) at(true, false);
        if (b && l) at(false, false);
    }
}

void extents(Cells const& cells, int& minX, int& maxX, int& minY, int& maxY) {
    minX = minY = INT_MAX; maxX = maxY = INT_MIN;
    for (auto& p : cells) {
        minX = std::min(minX, p.first);  maxX = std::max(maxX, p.first);
        minY = std::min(minY, p.second); maxY = std::max(maxY, p.second);
    }
}

void beams(Ctx& c, Cells const& cells, int ch) {
    int minX, maxX, minY, maxY; extents(cells, minX, maxX, minY, maxY);
    float cy = (minY + maxY) / 2.f * CELL + CELL / 2.f;
    int k = 0;
    for (float x = minX * CELL; x <= (maxX + 1) * CELL; x += 210.f, k++) {
        float w = 24.f + (k % 3) * 18.f;
        c.rect(x, cy, w, 900.f, ch, 28.f + (k % 2) * 6.f, true);
    }
}

// ───────────── круги, кольца, частицы по всему уровню ─────────────

void scatter(Ctx& c, Cells const& cells, int idx) {
    int minX, maxX, minY, maxY; extents(cells, minX, maxX, minY, maxY);
    float x0 = minX * CELL - 40.f, x1 = (maxX + 1) * CELL + 40.f;
    float yLo = 75.f, yHi = std::max(maxY + 7, 12) * CELL;
    static const int glowSets[3][3] = { {102,104,105}, {106,107,108}, {110,111,112} };

    int k = 0;
    for (float bx = x0; bx < x1; bx += 240.f, k++) {
        float x = bx + rnd(k, 1) * 160.f;
        float y = yLo + rnd(k, 2) * (yHi - yLo);
        float r = 26.f + rnd(k, 3) * 34.f;
        if (has(cells, (int)std::floor(x / CELL), (int)std::floor(y / CELL))) continue;
        int type = (int)(hsh(k, 4) % 4);
        float ph = rnd(k, 5) * 2.f * PI;

        switch (idx) {
            default:
            case 0: // MODERN: бледные диски, кольца, пунктирные круги, ромбы
                c.disc(x, y, r, (k & 1) ? 105 : 106);
                c.ring(x, y, r * 1.3f, 3.f, 102);
                c.dots(x, y, r * 1.65f, 20, 5.f, 101, ph, k);
                if (type & 1) c.rect(x, y, 11.f, 11.f, 104, 45.f, true);
                if (type == 2) c.disc(x, y, r * 0.5f, (k & 1) ? 106 : 105);
                break;
            case 1: { // GLOW: шары, кольца и орбиты из частиц
                int pick = k % 3;
                auto const& g = glowSets[pick];
                c.orb(x, y, r, g[0], g[1], g[2]);
                c.disc(x, y, r * 0.16f, 101);
                if (type <= 1) {
                    c.ring(x, y, r * 1.35f, 2.f, 101);
                    c.dots(x, y, r * 1.75f, 18, 5.f, g[2], ph, k);
                } else if (type == 2) {
                    c.dots(x, y, r * 1.25f, 14, 6.f, 101, ph, k);
                    c.dots(x, y, r * 1.65f, 22, 4.f, g[2], ph + 0.4f, k + 7);
                } else {
                    c.ring(x, y, r * 1.2f, 3.f, g[2]);
                    c.ring(x, y, r * 1.6f, 2.f, g[1]);
                }
                break;
            }
            case 2: // MINIMALISM: тонкие кольца, плоские диски, редкие точки
                c.ring(x, y, r * 1.5f, 2.f, 101);
                if (type < 2) c.disc(x, y, r * 0.7f, 102);
                if (type == 3) c.dots(x, y, r * 2.0f, 12, 3.f, 101, ph, k);
                break;
            case 3: // MINIMAL + GLOW: маленькие шары и тонкое кольцо
                c.orb(x, y, r * 0.7f, 102, 104, 114);
                c.ring(x, y, r * 1.1f, 2.f, 101);
                if (type == 2) c.dots(x, y, r * 1.5f, 12, 3.f, 101, ph, k);
                break;
        }
    }

    // пыль: мелкие частицы по всему уровню
    int j = 0;
    for (float x = x0; x < x1; x += 80.f, j++) {
        float px = x + rnd(j, 11) * 70.f;
        float py = yLo + rnd(j, 12) * (yHi - yLo);
        if (has(cells, (int)std::floor(px / CELL), (int)std::floor(py / CELL))) continue;
        float s = 2.f + rnd(j, 13) * 3.f;
        int ch = 101;
        if (idx == 0) ch = (j & 1) ? 102 : 101;
        else if (idx == 1) ch = (j & 1) ? 101 : 105;
        else if (idx == 3) ch = (j & 1) ? 101 : 114;
        c.rect(px, py, s, s, ch, 45.f, true);
    }
}

// ───────────── стили ─────────────

void drawModern(Ctx& c, Cells const& cells) {
    {
        std::vector<std::pair<int,int>> pts;
        for (auto& p : cells) pts.push_back({p.second, p.first});
        for (auto& r : mergeRuns(pts)) {
            float cx = r[1] * CELL + r[2] * CELL / 2.f;
            float cy = r[0] * CELL + CELL / 2.f;
            c.rect(cx, cy, r[2] * CELL - 9.f, CELL - 6.f, 103);
        }
    }
    outline(c, cells, 3.f, 101, 14);
    outline(c, cells, 4.f, 102, 1);

    for (auto& p : cells) {
        float x = p.first * CELL + CELL / 2.f;
        float y = p.second * CELL + CELL / 2.f;
        if (!has(cells, p.first, p.second + 1)) {
            float ty = p.second * CELL + CELL - 9.f;
            c.rect(x - 7.f, ty, 12.f, 4.f, 101);
            c.rect(x + 8.f, ty, 5.f, 4.f, 101);
        }
        bool mid = has(cells, p.first - 1, p.second) && has(cells, p.first + 1, p.second);
        if (mid && ((p.first * 7 + p.second * 13) % 5) == 0) {
            c.rect(x, y - 1.f, 11.f, 11.f, 104, 45.f);
        }
        bool t = !has(cells, p.first, p.second + 1);
        if (t && !has(cells, p.first + 1, p.second)) c.rect(x + 11.f, y + 11.f, 6.f, 6.f, 102);
        if (t && !has(cells, p.first - 1, p.second)) c.rect(x - 11.f, y + 11.f, 6.f, 6.f, 102);
    }
}

void drawGlow(Ctx& c, Cells const& cells) {
    outline(c, cells, 22.f, 102, 13, -7.f);
    outline(c, cells, 14.f, 104, 13, -3.f);
    outline(c, cells, 8.f,  105, 13, 0.f);
    outline(c, cells, 22.f, 106, 2, -7.f);
    outline(c, cells, 14.f, 107, 2, -3.f);
    outline(c, cells, 8.f,  108, 2, 0.f);
    for (int k = 0; k < 3; k++) {
        outline(c, cells, 5.f, 110 + k, 1, 3.f + k * 5.f);
        outline(c, cells, 5.f, 110 + k, 2, 3.f + k * 5.f);
    }
    outline(c, cells, 3.f, 101, 15);
    sparks(c, cells, 8.f, 24.f);
    beams(c, cells, 113);
}

void drawMinimal(Ctx& c, Cells const& cells) {
    int minX, maxX, minY, maxY; extents(cells, minX, maxX, minY, maxY);
    float midY = (minY + maxY) / 2.f;

    if (maxY - minY >= 3) {
        for (auto& r : edgeRuns(cells, 0, 1, true)) {
            if ((float)r[0] < midY) continue;
            float y = r[0] * CELL + CELL;
            float h = std::min((maxY + 8) * CELL - y, 360.f);
            if (h < 12.f) continue;
            float cx = r[1] * CELL + r[2] * CELL / 2.f;
            c.rect(cx, y + h / 2.f, 16.f, h, 102, 0.f, true);
        }
        for (auto& r : edgeRuns(cells, 0, -1, true)) {
            if ((float)r[0] >= midY) continue;
            float y = r[0] * CELL;
            if (y < 12.f) continue;
            float cx = r[1] * CELL + r[2] * CELL / 2.f;
            c.rect(cx, y / 2.f, 16.f, y, 102, 0.f, true);
        }
    }
    for (auto& r : edgeRuns(cells, 0, -1, true)) {
        float len = (float)r[2];
        c.rect(r[1] * CELL + len * CELL / 2.f, r[0] * CELL - 4.f, len * CELL, 8.f, 103, 0.f, true);
    }
    outline(c, cells, 2.f, 101, 2);
    for (auto& r : edgeRuns(cells, 0, 1, true)) {
        c.rect(r[1] * CELL + 20.f, r[0] * CELL + CELL - 8.f, 14.f, 2.f, 101);
    }
}

void drawMinimalGlow(Ctx& c, Cells const& cells) {
    outline(c, cells, 16.f, 102, 15, -5.f);
    outline(c, cells, 9.f,  104, 15, -2.f);
    outline(c, cells, 2.f,  101, 15);
    sparks(c, cells, 6.f, 16.f);
}

// ───────────── применение ─────────────

int clearDeco(LevelEditorLayer* lel) {
    std::vector<GameObject*> old;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_zOrder == TAG_Z) old.push_back(o);
    }
    for (auto o : old) lel->removeObject(o, false);
    return (int)old.size();
}

void applyStyle(int idx) {
    auto lel = LevelEditorLayer::get();
    if (!lel) return;

    clearDeco(lel);

    Cells cells;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_zOrder == TAG_Z) continue;
        if (o->m_objectType != GameObjectType::Solid) continue;
        if (std::fmod(std::fabs(o->getRotation()), 90.f) > 0.01f) continue;
        if (std::fabs(o->getScaleX() - 1.f) > 0.01f || std::fabs(o->getScaleY() - 1.f) > 0.01f) continue;
        auto p = o->getPosition();
        cells.insert({(int)std::floor(p.x / CELL), (int)std::floor(p.y / CELL)});
    }
    if (cells.empty()) {
        Notification::create("No blocks to decorate", NotificationIcon::Warning)->show();
        return;
    }

    std::string trig;
    int i = 0;
    for (auto& ch : chansFor(idx)) {
        trig += fmt::format("1,899,2,-30,3,{},36,1,10,0,23,{},7,{},8,{},9,{},35,{},17,{};",
                            15 + 30 * i, ch.id, ch.c.r, ch.c.g, ch.c.b, ch.op, ch.blend ? 1 : 0);
        i++;
    }
    lel->createObjectsFromString(trig, true, true);

    Ctx c{lel};
    switch (idx) {
        default:
        case 0: drawModern(c, cells); break;
        case 1: drawGlow(c, cells); break;
        case 2: drawMinimal(c, cells); break;
        case 3: drawMinimalGlow(c, cells); break;
    }
    scatter(c, cells, idx); // круги, кольца, частицы

    Notification::create(fmt::format("Decor applied ({} objects)", c.count), NotificationIcon::Success)->show();
}

// ───────────── UI в стиле MegaHack ─────────────

const ccColor3B C_PANEL  = {16, 16, 22};
const ccColor3B C_ROW    = {30, 30, 42};
const ccColor3B C_ACCENT = {138, 92, 255};
const ccColor3B C_TEXT   = {235, 235, 245};
const ccColor3B C_MUTED  = {140, 140, 160};

CCScale9Sprite* rounded(float w, float h, ccColor3B c, GLubyte op = 255) {
    auto s = CCScale9Sprite::create("square02_001.png");
    s->setContentSize({w, h});
    s->setColor(c);
    s->setOpacity(op);
    return s;
}

CCLabelBMFont* label(char const* text, char const* font, float scale, ccColor3B c, CCPoint anchor, CCPoint pos) {
    auto l = CCLabelBMFont::create(text, font);
    l->setScale(scale);
    l->setColor(c);
    l->setAnchorPoint(anchor);
    l->setPosition(pos);
    return l;
}

CCNode* pill(char const* text, float w, float h, ccColor3B bg, ccColor3B fg, float fontScale = 0.4f) {
    auto node = CCNode::create();
    node->setContentSize({w, h});
    auto b = rounded(w, h, bg);
    b->setPosition({w / 2, h / 2});
    node->addChild(b);
    node->addChild(label(text, "bigFont.fnt", fontScale, fg, {0.5f, 0.5f}, {w / 2, h / 2}));
    return node;
}

CCNode* makeRow(int idx, char const* name, char const* desc, float w, float h) {
    Pal pal = palFor(idx);

    auto node = CCNode::create();
    node->setContentSize({w, h});

    auto bg = rounded(w, h, C_ROW);
    bg->setPosition({w / 2, h / 2});
    node->addChild(bg);

    auto bar = rounded(5.f, h - 14.f, pal.accent);
    bar->setPosition({10.f, h / 2});
    node->addChild(bar);

    node->addChild(label(name, "bigFont.fnt", 0.42f, C_TEXT, {0.f, 0.5f}, {22.f, h / 2 + 8.f}));
    node->addChild(label(desc, "chatFont.fnt", 0.55f, C_MUTED, {0.f, 0.5f}, {22.f, h / 2 - 9.f}));

    ccColor3B sw[3] = { pal.bg, pal.block, pal.accent };
    for (int i = 0; i < 3; i++) {
        auto ring = rounded(16.f, 16.f, {70, 70, 90});
        ring->setPosition({w - 56.f + i * 18.f, h / 2});
        node->addChild(ring);
        auto dot = rounded(12.f, 12.f, sw[i]);
        dot->setPosition({w - 56.f + i * 18.f, h / 2});
        node->addChild(dot);
    }
    return node;
}

class StylePopup : public Popup {
protected:
    bool init() {
        constexpr float W = 300.f, H = 292.f;
        if (!Popup::init(W, H)) return false;

        if (m_bgSprite) m_bgSprite->setVisible(false);
        if (m_closeBtn) m_closeBtn->setVisible(false);

        auto panel = rounded(W, H, C_PANEL, 245);
        panel->setPosition({W / 2, H / 2});
        m_mainLayer->addChild(panel, -1);

        m_mainLayer->addChild(label("AUTO DECORATOR", "bigFont.fnt", 0.5f, C_TEXT, {0.f, 0.5f}, {16.f, H - 20.f}));
        m_mainLayer->addChild(label("pick a style", "chatFont.fnt", 0.55f, C_MUTED, {0.f, 0.5f}, {16.f, H - 36.f}));
        auto line = rounded(W - 32.f, 3.f, C_ACCENT);
        line->setPosition({W / 2, H - 46.f});
        m_mainLayer->addChild(line);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        auto closeBtn = CCMenuItemSpriteExtra::create(
            pill("X", 24.f, 24.f, {40, 40, 56}, C_TEXT, 0.4f), this, menu_selector(StylePopup::onCloseBtn));
        closeBtn->setPosition({W - 20.f, H - 22.f});
        menu->addChild(closeBtn);

        char const* names[4] = {"MODERN", "GLOW", "MINIMALISM", "MINIMAL + GLOW"};
        char const* descs[4] = {
            "Panels, rings, dotted circles",
            "Neon, glow orbs, particle rings",
            "Flat grey, thin rings, dust",
            "Thin line, small orbs, dust"
        };
        float rowW = W - 32.f, rowH = 42.f;
        for (int i = 0; i < 4; i++) {
            auto btn = CCMenuItemSpriteExtra::create(
                makeRow(i, names[i], descs[i], rowW, rowH), this, menu_selector(StylePopup::onStyle));
            btn->setTag(i);
            btn->setPosition({W / 2, H - 52.f - rowH / 2 - i * (rowH + 6.f)});
            menu->addChild(btn);
        }

        auto clr = CCMenuItemSpriteExtra::create(
            pill("REMOVE DECO", rowW, 30.f, {64, 26, 36}, {255, 110, 130}, 0.38f),
            this, menu_selector(StylePopup::onStyle));
        clr->setTag(99);
        clr->setPosition({W / 2, 29.f});
        menu->addChild(clr);

        return true;
    }

    void onCloseBtn(CCObject*) { this->onClose(nullptr); }

    void onStyle(CCObject* sender) {
        int tag = static_cast<CCNode*>(sender)->getTag();
        if (tag == 99) {
            if (auto lel = LevelEditorLayer::get()) {
                int n = clearDeco(lel);
                Notification::create(fmt::format("Removed {} objects", n), NotificationIcon::Success)->show();
            }
        } else {
            applyStyle(tag);
        }
        this->onClose(nullptr);
    }

public:
    static StylePopup* create() {
        auto ret = new StylePopup();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

} // namespace

class $modify(AutoDecoPause, EditorPauseLayer) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorPauseLayer::init(lel)) return false;
        auto menu = CCMenu::create();
        auto btn = CCMenuItemSpriteExtra::create(
            pill("AUTO DECO", 92.f, 26.f, C_ACCENT, {255, 255, 255}, 0.38f),
            this, menu_selector(AutoDecoPause::onAutoDeco));
        menu->addChild(btn);
        menu->setPosition({75.f, 30.f});
        this->addChild(menu);
        return true;
    }
    void onAutoDeco(CCObject*) { StylePopup::create()->show(); }
};
