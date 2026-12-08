#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {

constexpr int TAG_Z = 777;
constexpr float CELL = 30.f;

struct Chan  { int id; ccColor3B c; float op; bool blend; };
// dirs: 1=верх 2=низ 4=лево 8=право
struct Layer { float t; int ch; int dirs; };
struct Style {
    std::vector<Chan> chans;
    std::vector<Layer> layers;
    bool panel = false;
    int panelCh = 103;
    float panelScale = 0.7f;
    bool diamond = false;
    int diamondCh = 104;
};

Style makeStyle(int idx) {
    Style s;
    auto base = [&](ccColor3B bg, ccColor3B gr, ccColor3B ln, ccColor3B ob) {
        s.chans.push_back({1000, bg, 1.f, false});
        s.chans.push_back({1001, gr, 1.f, false});
        s.chans.push_back({1009, gr, 1.f, false});
        s.chans.push_back({1002, ln, 1.f, false});
        s.chans.push_back({1004, ob, 1.f, false}); // блоки И шипы: должны быть видны на фоне
    };
    switch (idx) {
        default:
        case 0: // 1. MODERN: светлый фон, тёмно-синие блоки, светлая рамка, сиреневый акцент, белые ромбы
            base({232,250,252}, {34,43,70}, {255,255,255}, {34,43,70});
            s.chans.push_back({101, {74,88,128}, 1.f, false});    // рамка
            s.chans.push_back({102, {176,132,255}, 1.f, false});  // сиреневый акцент сверху
            s.chans.push_back({103, {26,33,56}, 1.f, false});     // тёмная вставка
            s.chans.push_back({104, {255,255,255}, 1.f, false});  // ромбы
            s.panel = true; s.panelCh = 103; s.panelScale = 0.72f;
            s.diamond = true; s.diamondCh = 104;
            s.layers = { {4.f, 101, 14}, {4.f, 102, 1} };
            break;
        case 1: // 2. GLOW: тёмно-фиолетовый фон, неоновые контуры, бирюзовый сверху и по бокам, розовый снизу
            base({20,8,48}, {12,5,32}, {0,229,255}, {78,48,176});
            s.chans.push_back({101, {255,255,255}, 1.f, false});
            s.chans.push_back({102, {0,220,255}, 0.28f, true});
            s.chans.push_back({104, {120,240,255}, 0.55f, true});
            s.chans.push_back({105, {255,60,200}, 0.35f, true});
            s.chans.push_back({106, {255,130,225}, 1.f, false});
            s.chans.push_back({103, {110,70,230}, 0.35f, true});
            s.panel = true; s.panelCh = 103; s.panelScale = 0.85f;
            s.layers = { {14.f, 102, 13}, {7.f, 104, 13}, {14.f, 105, 2}, {3.f, 101, 13}, {3.f, 106, 2} };
            break;
        case 2: // 3. MINIMALISM: почти белый фон, плоские серые блоки, тонкий серый контур
            base({250,250,250}, {236,236,238}, {205,205,208}, {176,176,180});
            s.chans.push_back({101, {150,150,155}, 1.f, false});
            s.layers = { {2.f, 101, 15} };
            break;
        case 3: // 4. MINIMAL + GLOW: тёмный фон, тонкий белый контур и мягкое свечение
            base({12,12,14}, {18,18,20}, {200,225,255}, {64,64,74});
            s.chans.push_back({101, {255,255,255}, 1.f, false});
            s.chans.push_back({102, {120,200,255}, 0.35f, true});
            s.layers = { {8.f, 102, 15}, {2.f, 101, 15} };
            break;
    }
    return s;
}

// Один декоративный кусок: блок ID 1, отмасштабированный и перекрашенный кодом, без коллизии
void put(LevelEditorLayer* lel, float x, float y, float sx, float sy, int ch, float rot = 0.f) {
    auto obj = lel->createObject(1, ccp(x, y), false);
    if (!obj) return;
    obj->updateCustomScaleX(sx);
    obj->updateCustomScaleY(sy);
    if (rot != 0.f) obj->setRotation(rot);
    obj->m_zOrder = TAG_Z;
    obj->m_isNoTouch = true; // чтобы декор не убивал и не мешал
    if (obj->m_baseColor) obj->m_baseColor->m_colorID = ch;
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

    // удалить старый декор мода
    std::vector<GameObject*> old;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_zOrder == TAG_Z) old.push_back(o);
    }
    for (auto o : old) lel->removeObject(o, false);

    // сетка твёрдых блоков (шипы и прочее не трогаем)
    std::set<std::pair<int,int>> cells;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_zOrder == TAG_Z) continue;
        if (o->m_objectType != GameObjectType::Solid) continue;
        if (std::fmod(std::fabs(o->getRotation()), 90.f) > 0.01f) continue;
        if (std::fabs(o->getScaleX() - 1.f) > 0.01f || std::fabs(o->getScaleY() - 1.f) > 0.01f) continue;
        auto p = o->getPosition();
        cells.insert({(int)std::floor(p.x / CELL), (int)std::floor(p.y / CELL)});
    }
    if (cells.empty()) {
        Notification::create("Нет блоков для декора", NotificationIcon::Warning)->show();
        return;
    }

    Style st = makeStyle(idx);

    // цветовые триггеры в начале уровня
    std::string trig;
    int i = 0;
    for (auto& ch : st.chans) {
        trig += fmt::format("1,899,2,-30,3,{},36,1,10,0,23,{},7,{},8,{},9,{},35,{},17,{};",
                            15 + 30 * i, ch.id, ch.c.r, ch.c.g, ch.c.b, ch.op, ch.blend ? 1 : 0);
        i++;
    }
    lel->createObjectsFromString(trig, true, true);

    // панели и ромбы: строки блоков одним объектом
    if (st.panel || st.diamond) {
        std::vector<std::pair<int,int>> pts;
        for (auto& c : cells) pts.push_back({c.second, c.first});
        for (auto& r : mergeRuns(pts)) {
            float cy = r[0] * CELL + CELL / 2.f;
            if (st.panel) {
                float cx = r[1] * CELL + r[2] * CELL / 2.f;
                put(lel, cx, cy, r[2] - (1.f - st.panelScale), st.panelScale, st.panelCh);
            }
            if (st.diamond && r[2] >= 2) {
                float dx = r[1] * CELL + CELL / 2.f;
                put(lel, dx, cy, 0.35f, 0.35f, st.diamondCh, 45.f);
            }
        }
    }

    // контуры по открытым граням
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
                if (d.horiz) put(lel, mid, edge, len, L.t / CELL, L.ch);
                else         put(lel, edge, mid, L.t / CELL, len, L.ch);
            }
        }
    }

    Notification::create("Декор применён!", NotificationIcon::Success)->show();
}

class StylePopup : public Popup {
protected:
    bool init() {
        if (!Popup::init(240.f, 230.f)) return false;
        this->setTitle("Auto Decorator");
        auto menu = CCMenu::create();
        menu->setContentSize({200.f, 160.f});
        const char* names[4] = {"1. Modern", "2. Glow", "3. Minimalism", "4. Minimal+Glow"};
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
