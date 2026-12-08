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
