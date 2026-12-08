#include <Geode/modify/EditorPauseLayer.hpp>
#include "ui.hpp"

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
