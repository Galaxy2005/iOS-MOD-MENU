#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class $modify(FPSPauseLayer, PauseLayer) {
    bool init(bool unfocused) {
        if (!PauseLayer::init(unfocused)) {
            return false;
        }

        auto menu = CCMenu::create();
        auto sprite = ButtonSprite::create(
            "FPS", "goldFont.fnt", "GJ_button_01.png", 0.6f
        );
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(FPSPauseLayer::onFrameCounter)
        );

        button->setID("frame-counter-button"_spr);
        menu->addChild(button);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width - 35.f, winSize.height - 35.f});
        this->addChild(menu, 1000);

        return true;
    }

    void onFrameCounter(CCObject*) {
        createQuickPopup(
            "Frame Counter",
            "Choose whether to show the FPS counter.",
            "Enable",
            "Disable",
            280.f,
            [](FLAlertLayer*, bool disable) {
                CCDirector::sharedDirector()->toggleShowFPS(
                    !disable, "chatFont.fnt", {0.f, 0.f}
                );
            }
        );
    }
};
