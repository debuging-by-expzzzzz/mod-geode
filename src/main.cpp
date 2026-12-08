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
// dirs: 1=top 2=bottom 4=left 8=right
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
        s.chans.push_back({1004, ob, 1.f, false});
    };
    switch (idx) {
        default:
        case 0: // MODERN
            base({232,250,252}, {34,43,70}, {255,255,255}, {34,43,70});
            s.chans.push_back({101, {74,88,128}, 1.f, false});
            s.chans.push_back({102, {176,132,255}, 1.f, false});
            s.chans.push_back({103, {26,33,56}, 1.f, false});
            s.chans.push_back({104, {255,255,255}, 1.f, false});
            s.panel = true; s.panelCh = 103; s.panelScale = 0.72f;
            s.diamond = true; s.diamondCh = 104;
            s.layers = { {4.f, 101, 14}, {4.f, 102, 1} };
            break;
        case 1: // GLOW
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
        case 2: // MINIMALISM
            base({250,250,250}, {236,236,238}, {205,205,208}, {176,176,180});
            s.chans.push_back({101, {150,150,155}, 1.f, false});
            s.layers = { {2.f, 101, 15} };
            break;
        case 3: // MINIMAL + GLOW
            base({12,12,14}, {18,18,20}, {200,225,255}, {64,64,74});
            s.chans.push_back({101, {255,255,255}, 1.f, false});
            s.chans.push_back({102, {120,200,255}, 0.35f, true});
            s.layers = { {8.f, 102, 15}, {2.f, 101, 15} };
            break;
    }
    return s;
}

ccColor3B chanColor(Style const& s, int id, ccColor3B fallback) {
    for (auto& c : s.chans) if (c.id == id) return c.c;
    return fallback;
}

void put(LevelEditorLayer* lel, float x, float y, float sx, float sy, int ch, float rot = 0.f) {
    auto obj = lel->createObject(1, ccp(x, y), false);
    if (!obj) return;
    obj->updateCustomScaleX(sx);
    obj->updateCustomScaleY(sy);
    if (rot != 0.f) obj->setRotation(rot);
    obj->m_zOrder = TAG_Z;
    obj->m_isNoTouch = true;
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
        Notification::create("No blocks to decorate", NotificationIcon::Warning)->show();
        return;
    }

    Style st = makeStyle(idx);

    std::string trig;
    int i = 0;
    for (auto& ch : st.chans) {
        trig += fmt::format("1,899,2,-30,3,{},36,1,10,0,23,{},7,{},8,{},9,{},35,{},17,{};",
                            15 + 30 * i, ch.id, ch.c.r, ch.c.g, ch.c.b, ch.op, ch.blend ? 1 : 0);
        i++;
    }
    lel->createObjectsFromString(trig, true, true);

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

    Notification::create("Decor applied", NotificationIcon::Success)->show();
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

// плоская «таблетка» с текстом по центру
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
    Style st = makeStyle(idx);
    ccColor3B accent = chanColor(st, st.chans.size() > 6 && idx == 1 ? 104 : 101, C_ACCENT);
    if (idx == 1) accent = {0, 229, 255};
    if (idx == 0) accent = chanColor(st, 102, C_ACCENT);

    auto node = CCNode::create();
    node->setContentSize({w, h});

    auto bg = rounded(w, h, C_ROW);
    bg->setPosition({w / 2, h / 2});
    node->addChild(bg);

    auto bar = rounded(5.f, h - 14.f, accent);
    bar->setPosition({10.f, h / 2});
    node->addChild(bar);

    node->addChild(label(name, "bigFont.fnt", 0.42f, C_TEXT, {0.f, 0.5f}, {22.f, h / 2 + 8.f}));
    node->addChild(label(desc, "chatFont.fnt", 0.55f, C_MUTED, {0.f, 0.5f}, {22.f, h / 2 - 9.f}));

    // превью палитры: фон / блоки / акцент
    ccColor3B sw[3] = {
        chanColor(st, 1000, C_ROW),
        chanColor(st, 1004, C_ROW),
        idx == 0 ? chanColor(st, 102, C_ACCENT) : chanColor(st, 101, C_ACCENT)
    };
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

        // убираем стандартный GD-фон и кнопку закрытия
        if (m_bgSprite) m_bgSprite->setVisible(false);
        if (m_closeBtn) m_closeBtn->setVisible(false);

        auto panel = rounded(W, H, C_PANEL, 245);
        panel->setPosition({W / 2, H / 2});
        m_mainLayer->addChild(panel, -1);

        // шапка
        m_mainLayer->addChild(label("AUTO DECORATOR", "bigFont.fnt", 0.5f, C_TEXT, {0.f, 0.5f}, {16.f, H - 20.f}));
        m_mainLayer->addChild(label("pick a style", "chatFont.fnt", 0.55f, C_MUTED, {0.f, 0.5f}, {16.f, H - 36.f}));
        auto line = rounded(W - 32.f, 3.f, C_ACCENT);
        line->setPosition({W / 2, H - 46.f});
        m_mainLayer->addChild(line);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        // кнопка закрытия
        auto closeBtn = CCMenuItemSpriteExtra::create(
            pill("X", 24.f, 24.f, {40, 40, 56}, C_TEXT, 0.4f), this, menu_selector(StylePopup::onCloseBtn));
        closeBtn->setPosition({W - 20.f, H - 22.f});
        menu->addChild(closeBtn);

        // ряды стилей
        char const* names[4] = {"MODERN", "GLOW", "MINIMALISM", "MINIMAL + GLOW"};
        char const* descs[4] = {
            "Light bg, navy blocks, lilac accent",
            "Neon outlines on deep violet",
            "Flat grey, thin lines",
            "Thin white outline + soft glow"
        };
        float rowW = W - 32.f, rowH = 42.f;
        for (int i = 0; i < 4; i++) {
            auto btn = CCMenuItemSpriteExtra::create(
                makeRow(i, names[i], descs[i], rowW, rowH), this, menu_selector(StylePopup::onStyle));
            btn->setTag(i);
            btn->setPosition({W / 2, H - 52.f - rowH / 2 - i * (rowH + 6.f)});
            menu->addChild(btn);
        }

        // снять декор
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
