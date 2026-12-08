#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <algorithm>
#include <array>
#include <set>
#include <map>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {

constexpr int TAG_Z = 777;
constexpr float CELL = 30.f;

struct Chan  { int id; ccColor3B c; float op; bool blend; };
// dirs: 1=верх 2=низ 4=лево 8=право
struct Layer { float t; int ch; int dirs; int zl; };
struct Style { std::vector<Chan> chans; std::vector<Layer> layers; bool panel; };

Style makeStyle(int idx) {
    Style s;
    auto base = [&](ccColor3B bg, ccColor3B gr, ccColor3B ln, ccColor3B ob) {
        s.chans.push_back({1000, bg, 1.f, false});
        s.chans.push_back({1001, gr, 1.f, false});
        s.chans.push_back({1009, gr, 1.f, false});
        s.chans.push_back({1002, ln, 1.f, false});
        s.chans.push_back({1004, ob, 1.f, false});
    };
    s.panel = false;
    switch (idx) {
        default:
        case 0: // Minimalism
            base({16,16,18}, {22,22,24}, {230,230,230}, {16,16,18});
            s.chans.push_back({101, {235,235,235}, 1.f, false});
            s.layers = { {3.f, 101, 15, 5} };
            break;
        case 1: // Modern
            base({14,17,32}, {22,27,52}, {88,166,255}, {30,37,70});
            s.chans.push_back({101, {88,166,255}, 1.f, false});
            s.chans.push_back({102, {60,80,150}, 1.f, false});
            s.chans.push_back({103, {40,50,92}, 1.f, false});
            s.panel = true;
            s.layers = { {4.f, 101, 1, 5}, {2.f, 102, 14, 5} };
            break;
        case 2: // Glow
            base({4,4,14}, {8,8,24}, {0,229,255}, {6,6,16});
            s.chans.push_back({101, {255,255,255}, 1.f, false});
            s.chans.push_back({102, {0,229,255}, 0.30f, true});
            s.chans.push_back({104, {0,229,255}, 0.60f, true});
            s.layers = { {16.f, 102, 15, 5}, {8.f, 104, 15, 5}, {3.f, 101, 15, 5} };
            break;
        case 3: // Minimal + Glow
            base({12,12,14}, {18,18,20}, {200,225,255}, {12,12,14});
            s.chans.push_back({101, {255,255,255}, 1.f, false});
            s.chans.push_back({102, {120,200,255}, 0.35f, true});
            s.layers = { {9.f, 102, 15, 5}, {2.f, 101, 15, 5} };
            break;
    }
    return s;
}

void put(std::string& out, float x, float y, float sx, float sy, int ch, int zl) {
    out += fmt::format("1,1,2,{},3,{},21,{},24,{},25,{},128,{},129,{},121,1;",
                       x, y, ch, zl, TAG_Z, sx, sy);
}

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

void applyStyle(int idx) {
    auto lel = LevelEditorLayer::get();
    if (!lel) return;

    std::vector<GameObject*> old;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_zOrder == TAG_Z) old.push_back(o);
    }
    for (auto o : old) lel->removeObject(o, false);

    std::set<std::pair<int,int>> cells;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_objectType != GameObjectType::Solid) continue;
        if (std::fmod(std::fabs(o->getRotation()), 90.f) > 0.01f) continue;
        auto p = o->getPosition();
        cells.insert({(int)std::floor(p.x / CELL), (int)std::floor(p.y / CELL)});
    }
    if (cells.empty()) {
        Notification::create("Нет блоков для декора", NotificationIcon::Warning)->show();
        return;
    }

    Style st = makeStyle(idx);
    std::string out;

    if (st.panel) {
        std::vector<std::pair<int,int>> pts;
        for (auto& c : cells) pts.push_back({c.second, c.first});
        for (auto& r : mergeRuns(pts)) {
            float cx = r[1] * CELL + r[2] * CELL / 2.f;
            float cy = r[0] * CELL + CELL / 2.f;
            put(out, cx, cy, r[2] - 0.3f, 0.7f, 103, 5);
        }
    }

    struct Dir { int bit, dx, dy; bool horiz; };
    const Dir dirs[4] = { {1,0,1,true}, {2,0,-1,true}, {4,-1,0,false}, {8,1,0,false} };
    for (auto& L : st.layers) {
        for (auto& d : dirs) {
            if (!(L.dirs & d.bit)) continue;
            std::vector<std::pair<int,int>> pts;
            for (auto& c : cells) {
                if (cells.count({c.first + d.dx, c.second + d.dy})) continue;
                pts.push_back(d.horiz ? std::make_pair(c.second, c.first)
                                      : std::make_pair(c.first, c.second));
            }
            for (auto& r : mergeRuns(pts)) {
                float len = (float)r[2];
                float mid = r[1] * CELL + len * CELL / 2.f;
                float edge = r[0] * CELL + CELL / 2.f + (CELL / 2.f - L.t / 2.f) * (d.horiz ? d.dy : d.dx);
                if (d.horiz) put(out, mid, edge, len, L.t / CELL, L.ch, L.zl);
                else         put(out, edge, mid, L.t / CELL, len, L.ch, L.zl);
            }
        }
    }

    int i = 0;
    for (auto& ch : st.chans) {
        out += fmt::format("1,899,2,-30,3,{},36,1,10,0,23,{},7,{},8,{},9,{},35,{},17,{};",
                           15 + 30 * i, ch.id, ch.c.r, ch.c.g, ch.c.b, ch.op, ch.blend ? 1 : 0);
        i++;
    }

    lel->createObjectsFromString(out, true, true);
    Notification::create("Декор применён!", NotificationIcon::Success)->show();
}

class StylePopup : public Popup {
protected:
    bool init() {
        if (!Popup::init(240.f, 230.f)) return false;
        this->setTitle("Auto Decorator");
        auto menu = CCMenu::create();
        menu->setContentSize({200.f, 160.f});
        const char* names[4] = {"1. Minimalism", "2. Modern", "3. Glow", "4. Minimal+Glow"};
        for (int i = 0; i < 4; i++) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(names[i]), this, menu_selector(StylePopup::onStyle));
            btn->setTag(i);
            menu->addChild(btn);
        }
        menu->setLayout(ColumnLayout::create()->setGap(6.f)->setAxisReverse(true));
        m_mainLayer->addChildAtPosition(menu, Anchor::Center, {0.f, -10.f});
        return true;
    }
    void onStyle(CCObject* sender) {
        applyStyle(static_cast<CCNode*>(sender)->getTag());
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
            ButtonSprite::create("Auto Deco"), this, menu_selector(AutoDecoPause::onAutoDeco));
        menu->addChild(btn);
        menu->setPosition({75.f, 30.f});
        this->addChild(menu);
        return true;
    }
    void onAutoDeco(CCObject*) { StylePopup::create()->show(); }
};
