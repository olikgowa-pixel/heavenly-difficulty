#include <Geode/Geode.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <string>

using namespace geode::prelude;

std::string getLevelKey(GJGameLevel* level) {
    if (!level) return "";
    if (level->m_levelID.value() > 0) {
        return "online_" + std::to_string(level->m_levelID.value());
    }
    return "local_" + std::string(level->m_levelName);
}

bool isHeavenlyLevel(GJGameLevel* level) {
    auto key = getLevelKey(level);
    if (key.empty()) return false;
    return Mod::get()->getSavedValue<bool>(key, false);
}

void setHeavenlyLevel(GJGameLevel* level, bool state) {
    auto key = getLevelKey(level);
    if (key.empty()) return;
    Mod::get()->setSavedValue<bool>(key, state);
}

void applyHeavenlyVisuals(CCNode* container, GJGameLevel* level) {
    if (!container || !level) return;

    auto diffSprite = typeinfo_cast<GJDifficultySprite*>(container->getChildByID("difficulty-sprite"));
    if (diffSprite) {
        if (isHeavenlyLevel(level)) {
            auto spriteName = Mod::get()->expandSpriteName("heavenly.png");
            auto tex = CCTextureCache::get()->addImage(spriteName.c_str(), false);
            if (tex) {
                diffSprite->setTexture(tex);
                auto size = tex->getContentSize();
                diffSprite->setTextureRect(CCRect(0, 0, size.width, size.height));
                diffSprite->setScale(0.21f);
            }
        } else {
            diffSprite->updateDifficultyFrame(static_cast<int>(level->getAverageDifficulty()), GJDifficultyName::Short);
            diffSprite->setScale(1.0f);
        }
    }

    auto starsLabel = typeinfo_cast<CCLabelBMFont*>(container->getChildByID("stars-label"));
    if (starsLabel) {
        if (isHeavenlyLevel(level)) {
            starsLabel->setString("1.5");
            starsLabel->setZOrder(10);
        } else if (level->m_stars.value() > 0) {
            starsLabel->setString(std::to_string(level->m_stars.value()).c_str());
        }
    }
}

class $modify(HeavenlyLevelCell, LevelCell) {
    void loadFromLevel(GJGameLevel* level) {
        LevelCell::loadFromLevel(level);
        if (!isHeavenlyLevel(level)) return;

        if (auto diffContainer = this->m_mainLayer->getChildByID("difficulty-container")) {
            applyHeavenlyVisuals(diffContainer, level);
        }
    }
};

class $modify(HeavenlyLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool p1) {
        if (!LevelInfoLayer::init(level, p1)) return false;

        if (isHeavenlyLevel(level)) {
            applyHeavenlyVisuals(this, level);
        }

        if (auto leftMenu = this->getChildByID("left-side-menu")) {
            auto btnSprite = CircleButtonSprite::createWithSpriteFrameName(
                "star_small01_001.png",
                1.0f,
                CircleBaseColor::Cyan,
                CircleBaseSize::Medium
            );
            auto toggleBtn = CCMenuItemSpriteExtra::create(
                btnSprite,
                this,
                menu_selector(HeavenlyLevelInfoLayer::onToggleHeavenly)
            );
            toggleBtn->setID("toggle-heavenly-btn"_spr);
            leftMenu->addChild(toggleBtn);
            leftMenu->updateLayout();
        }

        return true;
    }

    void onToggleHeavenly(CCObject*) {
        bool nextState = !isHeavenlyLevel(this->m_level);
        setHeavenlyLevel(this->m_level, nextState);
        applyHeavenlyVisuals(this, this->m_level);

        Notification::create(
            nextState ? "Ustawiono trudnosc: Heavenly 1.5*!" : "Przywrocono domyslna trudnosc",
            NotificationIcon::Success
        )->show();
    }
};
