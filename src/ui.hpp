#pragma once
#include "apply.hpp"

namespace {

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
