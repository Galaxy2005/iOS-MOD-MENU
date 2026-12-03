#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class FrameCounterOverlay : public CCNode {
protected:
    CCLabelBMFont* m_label = nullptr;
    unsigned long long m_frame = 0;

    bool init() {
        if (!CCNode::init()) return false;

        m_label = CCLabelBMFont::create("Frame: 0", "chatFont.fnt");
        if (!m_label) return false;

        m_label->setAnchorPoint({0.f, 1.f});
        m_label->setScale(.65f);
        m_label->setColor({255, 255, 255});
        this->addChild(m_label);
        this->scheduleUpdate();
        return true;
    }

    void update(float) override {
        ++m_frame;
        m_label->setString(fmt::format("Frame: {}", m_frame).c_str());
    }

public:
    static FrameCounterOverlay* create() {
        auto ret = new FrameCounterOverlay();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(FrameCounterPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = CCMenu::create();
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Frames", "goldFont.fnt", "GJ_button_01.png", .55f),
            this,
            menu_selector(FrameCounterPauseLayer::onFrameCounter)
        );
        button->setID("frame-counter-button"_spr);
        menu->addChild(button);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width - 45.f, winSize.height - 35.f});
        this->addChild(menu, 1000);
    }

    void onFrameCounter(CCObject*) {
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene) return;

        if (auto overlay = scene->getChildByID("frame-counter-overlay"_spr)) {
            overlay->removeFromParent();
            return;
        }

        auto overlay = FrameCounterOverlay::create();
        overlay->setID("frame-counter-overlay"_spr);
        overlay->setPosition({8.f, CCDirector::sharedDirector()->getWinSize().height - 8.f});
        scene->addChild(overlay, 10000);
    }
};
