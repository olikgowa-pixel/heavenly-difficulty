#include <Geode/Geode.hpp>
#include <Geode/modify/GJDifficultySprite.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

bool isHeavenlyLevel(GJGameLevel* level) {
    if (!level) return false;
    // Poziom oceniony na 1 gwiazdke, ktory NIE jest Auto
    return level->m_stars.value() == 1 && !level->m_autoLevel;
}

void applyHeavenlySprite(GJDifficultySprite* sprite) {
    if (!sprite) return;
    auto spriteName = Mod::get()->expandSpriteName("heavenly.png");
    auto tex = CCTextureCache::get()->addImage(spriteName.c_str(), false);
    if (tex) {
        sprite->setTexture(tex);
        auto size = tex->getContentSize();
        sprite->setTextureRect(CCRect(0, 0, size.width, size.height));
        sprite->setScale(0.32f);
    }
}

class $modify(HeavenlyLevelCell, LevelCell) {
    void loadFromLevel(GJGameLevel* level) {
        LevelCell::loadFromLevel(level);
        if (!isHeavenlyLevel(level)) return;

        if (auto diffContainer = this->m_mainLayer->getChildByID("difficulty-container")) {
            if (auto diffSprite = typeinfo_cast<GJDifficultySprite*>(diffContainer->getChildByID("difficulty-sprite"))) {
                applyHeavenlySprite(diffSprite);
            }
            if (auto starsLabel = typeinfo_cast<CCLabelBMFont*>(diffContainer->getChildByID("stars-label"))) {
                starsLabel->setString("1.5");
            }
        }
    }
};

class $modify(HeavenlyLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool p1) {
        if (!LevelInfoLayer::init(level, p1)) return false;
        if (!isHeavenlyLevel(level)) return true;

        if (auto diffSprite = typeinfo_cast<GJDifficultySprite*>(this->getChildByID("difficulty-sprite"))) {
            applyHeavenlySprite(diffSprite);
        }
        if (auto starsLabel = typeinfo_cast<CCLabelBMFont*>(this->getChildByID("stars-label"))) {
            starsLabel->setString("1.5");
        }
        return true;
    }
};
