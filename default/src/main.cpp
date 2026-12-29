#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

struct VanillaFace {
    std::string frameName;
    std::string defaultStars;
};

static std::vector<VanillaFace> g_vanillaFaces = {
    { "difficulty_00_btn_001.png", "0" },   // NA
    { "difficulty_auto_btn_001.png", "1" }, // Auto
    { "difficulty_01_btn_001.png", "2" },   // Easy
    { "difficulty_02_btn_001.png", "3" },   // Normal
    { "difficulty_03_btn_001.png", "5" },   // Hard
    { "difficulty_04_btn_001.png", "7" },   // Harder
    { "difficulty_05_btn_001.png", "9" },   // Insane
    { "difficulty_07_btn_001.png", "10" },  // Easy Demon
    { "difficulty_08_btn_001.png", "10" },  // Medium Demon
    { "difficulty_06_btn_001.png", "10" },  // Hard Demon
    { "difficulty_09_btn_001.png", "10" },  // Insane Demon
    { "difficulty_10_btn_001.png", "10" }   // Extreme Demon
};

class SimpleFakeRatePopup : public geode::Popup<int, std::function<void()>> {
protected:
    int m_levelID;
    std::function<void()> m_onApply;
    std::string m_selectedFrame = "difficulty_02_btn_001.png";
    int m_featureState = 0; // 0=None, 1=Featured, 2=Epic, 3=Legendary, 4=Mythic
    TextInput* m_starsInput = nullptr;

    bool setup(int levelID, std::function<void()> onApply) override {
        m_levelID = levelID;
        m_onApply = onApply;
        this->setTitle("Simple Fake Rate");

        auto winSize = m_mainLayer->getContentSize();
        auto key = fmt::format("lvl_{}", levelID);

        // Load saved settings if they exist
        std::string savedStars = "3";
        if (Mod::get()->hasSavedValue(key)) {
            auto obj = Mod::get()->getSavedValue<matjson::Value>(key);
            m_selectedFrame = obj["frame"].asString().unwrapOr("difficulty_02_btn_001.png");
            savedStars = obj["stars"].asString().unwrapOr("3");
            m_featureState = obj["feature"].asInt().unwrapOr(0);
        }

        // Grid of Vanilla Faces
        auto gridMenu = CCMenu::create();
        gridMenu->setContentSize({ 320.f, 110.f });
        gridMenu->setPosition({ winSize.width / 2, winSize.height / 2 + 20.f });
        gridMenu->setLayout(
            RowLayout::create()
                ->setGrowCrossAxis(true)
                ->setCrossAxisOverflow(false)
                ->setGap(12.f)
        );

        for (size_t i = 0; i < g_vanillaFaces.size(); i++) {
            auto spr = CCSprite::createWithSpriteFrameName(g_vanillaFaces[i].frameName.c_str());
            if (!spr) continue;
            spr->setScale(0.7f);

            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(SimpleFakeRatePopup::onPickFace));
            btn->setTag(static_cast<int>(i));
            gridMenu->addChild(btn);
        }
        gridMenu->updateLayout();
        m_mainLayer->addChild(gridMenu);

        // Star Input Box
        m_starsInput = TextInput::create(100.f, "Stars");
        m_starsInput->setPosition({ winSize.width / 2, 58.f });
        m_starsInput->setString(savedStars);
        m_starsInput->setCommonFilter(CommonFilter::Any);
        m_mainLayer->addChild(m_starsInput);

        // Bottom Buttons: Feature, Reset, Apply
        auto bottomMenu = CCMenu::create();
        bottomMenu->setPosition({ winSize.width / 2, 24.f });
        bottomMenu->setLayout(RowLayout::create()->setGap(10.f));

        auto featBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Feature", 55, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.5f),
            this, menu_selector(SimpleFakeRatePopup::onCycleFeature)
        );
        auto resetBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Reset", 50, true, "bigFont.fnt", "GJ_button_06.png", 24.f, 0.5f),
            this, menu_selector(SimpleFakeRatePopup::onReset)
        );
        auto applyBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Apply", 55, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.5f),
            this, menu_selector(SimpleFakeRatePopup::onSave)
        );

        bottomMenu->addChild(featBtn);
        bottomMenu->addChild(resetBtn);
        bottomMenu->addChild(applyBtn);
        bottomMenu->updateLayout();
        m_mainLayer->addChild(bottomMenu);

        return true;
    }

    void onPickFace(CCObject* sender) {
        int idx = sender->getTag();
        m_selectedFrame = g_vanillaFaces[idx].frameName;
        m_starsInput->setString(g_vanillaFaces[idx].defaultStars);
    }

    void onCycleFeature(CCObject*) {
        m_featureState = (m_featureState + 1) % 5;
        const char* names[] = { "None", "Featured", "Epic", "Legendary", "Mythic" };
        Notification::create(fmt::format("Feature: {}", names[m_featureState]), NotificationIcon::Info)->show();
    }

    void onReset(CCObject*) {
        Mod::get()->setSavedValue(fmt::format("lvl_{}", m_levelID), matjson::Value());
        if (m_onApply) m_onApply();
        this->onClose(nullptr);
    }

    void onSave(CCObject*) {
        matjson::Value obj;
        obj["frame"] = m_selectedFrame;
        obj["stars"] = m_starsInput->getString();
        obj["feature"] = m_featureState;
        Mod::get()->setSavedValue(fmt::format("lvl_{}", m_levelID), obj);
        if (m_onApply) m_onApply();
        this->onClose(nullptr);
    }

public:
    static SimpleFakeRatePopup* create(int levelID, std::function<void()> onApply) {
        auto ret = new SimpleFakeRatePopup();
        if (ret && ret->initAnchored(360.f, 240.f, levelID, onApply)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (auto menu = this->getChildByID("left-side-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MyLevelInfoLayer::onOpenPopup));
            menu->addChild(btn);
            menu->updateLayout();
        }

        applyFakeRate();
        return true;
    }

    void onOpenPopup(CCObject*) {
        SimpleFakeRatePopup::create(m_level->m_levelID, [this]() {
            this->applyFakeRate();
        })->show();
    }

    void applyFakeRate() {
        auto key = fmt::format("lvl_{}", m_level->m_levelID);
        if (!Mod::get()->hasSavedValue(key)) return;

        auto obj = Mod::get()->getSavedValue<matjson::Value>(key);
        auto frameName = obj["frame"].asString().unwrapOr("");
        if (frameName.empty()) return;

        if (m_difficultySprite) {
            if (auto frame = CCSpriteFrameCache::get()->spriteFrameByName(frameName.c_str())) {
                m_difficultySprite->setDisplayFrame(frame);
            }
            int feat = obj["feature"].asInt().unwrapOr(0);
            m_difficultySprite->updateFeatureState(static_cast<GJFeatureState>(feat));
        }

        if (m_starsLabel) {
            m_starsLabel->setVisible(true);
            m_starsLabel->setString(obj["stars"].asString().unwrapOr("0").c_str());
        }

        if (m_starsIcon) {
            m_starsIcon->setVisible(true);
        }
    }
};
