#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include "MacroManager.hpp"

using namespace geode::prelude;

class $modify(BotPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        // Find Geode's standard left-side vertical menu on the PauseLayer
        auto leftMenu = this->getChildByID("left-button-menu");
        if (!leftMenu) {
            // Fallback menu positioned safely relative to screen size
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto fallback = CCMenu::create();
            fallback->setPosition({ 35.f, winSize.height / 2.f });
            fallback->setLayout(
                ColumnLayout::create()
                    ->setGap(8.f)
                    ->setAxisAlignment(AxisAlignment::Center)
            );
            this->addChild(fallback, 100);
            leftMenu = fallback;
        }

        // 1. Toggle Record / Play / Off button
        auto modeLbl = CCLabelBMFont::create("REC", "bigFont.fnt");
        modeLbl->setScale(0.45f);
        auto modeSpr = CircleButtonSprite::create(
            modeLbl,
            CircleBaseColor::Green,
            CircleBaseSize::Small
        );
        auto modeBtn = CCMenuItemSpriteExtra::create(
            modeSpr,
            this,
            menu_selector(BotPauseLayer::onToggleMode)
        );
        modeBtn->setID("universalbot-mode-btn"_spr);
        leftMenu->addChild(modeBtn);

        // 2. Export Macro button
        auto expLbl = CCLabelBMFont::create("EXP", "bigFont.fnt");
        expLbl->setScale(0.45f);
        auto expSpr = CircleButtonSprite::create(
            expLbl,
            CircleBaseColor::Cyan,
            CircleBaseSize::Small
        );
        auto expBtn = CCMenuItemSpriteExtra::create(
            expSpr,
            this,
            menu_selector(BotPauseLayer::onExport)
        );
        expBtn->setID("universalbot-export-btn"_spr);
        leftMenu->addChild(expBtn);

        // 3. Load Macro button
        auto impLbl = CCLabelBMFont::create("LOAD", "bigFont.fnt");
        impLbl->setScale(0.4f);
        auto impSpr = CircleButtonSprite::create(
            impLbl,
            CircleBaseColor::Blue,
            CircleBaseSize::Small
        );
        auto impBtn = CCMenuItemSpriteExtra::create(
            impSpr,
            this,
            menu_selector(BotPauseLayer::onImport)
        );
        impBtn->setID("universalbot-import-btn"_spr);
        leftMenu->addChild(impBtn);

        leftMenu->updateLayout();
    }

    void onToggleMode(CCObject*) {
        auto& mgr = MacroManager::get();
        if (mgr.state == BotState::Off) {
            mgr.inputs.clear();
            mgr.state = BotState::Record;
            FLAlertLayer::create("UniversalBot", "Mode: RECORDING (240 TPS)", "OK")->show();
        } else if (mgr.state == BotState::Record) {
            mgr.state = BotState::Playback;
            FLAlertLayer::create("UniversalBot", "Mode: PLAYBACK", "OK")->show();
        } else {
            mgr.state = BotState::Off;
            FLAlertLayer::create("UniversalBot", "Mode: OFF", "OK")->show();
        }
    }

    void onExport(CCObject*) {
        auto pl = PlayLayer::get();
        std::string name = pl && pl->m_level ? pl->m_level->m_levelName : "custom_macro";
        if (MacroManager::get().exportMacro(name)) {
            FLAlertLayer::create("Exported", "Saved " + name + ".ubot.json to Geode save folder!", "OK")->show();
        }
    }

    void onImport(CCObject*) {
        auto pl = PlayLayer::get();
        std::string name = pl && pl->m_level ? pl->m_level->m_levelName : "custom_macro";
        if (MacroManager::get().importMacro(name + ".ubot.json")) {
            MacroManager::get().state = BotState::Playback;
            FLAlertLayer::create("Loaded", "Loaded macro & switched to Playback!", "OK")->show();
        } else {
            FLAlertLayer::create("Not Found", "No saved macro found for this level.", "OK")->show();
        }
    }
};

