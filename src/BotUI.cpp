#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include "MacroManager.hpp"

using namespace geode::prelude;

class UniversalBotPopup : public geode::Popup {
protected:
    CCNode* m_tabContainer = nullptr;
    CCLabelBMFont* m_statusLabel = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() override {
        if (!Popup::init(380.f, 255.f, "GJ_square01.png")) return false;
        this->setTitle("UniversalBot v0.3.0");
        auto winSize = m_mainLayer->getContentSize();

        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({ winSize.width / 2.f, winSize.height - 46.f });
        tabMenu->setLayout(RowLayout::create()->setGap(10.f));
        m_mainLayer->addChild(tabMenu);

        auto addTab = [&](const char* title, const char* tex, SEL_MenuHandler cb) {
            tabMenu->addChild(CCMenuItemSpriteExtra::create(
                ButtonSprite::create(title, "goldFont.fnt", tex, 0.6f), this, cb
            ));
        };
        addTab("Bot", "GJ_button_01.png", menu_selector(UniversalBotPopup::onTabBot));
        addTab("Visuals", "GJ_button_02.png", menu_selector(UniversalBotPopup::onTabVisuals));
        addTab("Settings & Info", "GJ_button_04.png", menu_selector(UniversalBotPopup::onTabInfo));
        tabMenu->updateLayout();

        m_tabContainer = CCNode::create();
        m_tabContainer->setContentSize(winSize);
        m_mainLayer->addChild(m_tabContainer);
        this->buildTab(0);
        return true;
    }

    void buildTab(int tab) {
        m_tabContainer->removeAllChildren();
        m_statusLabel = nullptr;
        m_speedLabel = nullptr;
        auto& mgr = MacroManager::get();
        auto winSize = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_tabContainer->addChild(menu);

        auto addBtn = [&](const char* title, const char* tex, float scale, CCPoint pos, SEL_MenuHandler cb) {
            auto btn = CCMenuItemSpriteExtra::create(ButtonSprite::create(title, "goldFont.fnt", tex, scale), this, cb);
            btn->setPosition(pos);
            menu->addChild(btn);
        };
        auto addToggle = [&](const char* label, bool val, CCPoint pos, SEL_MenuHandler cb) {
            auto tog = CCMenuItemToggler::createWithStandardSprites(this, cb, 0.72f);
            tog->toggle(val);
            tog->setPosition(pos);
            menu->addChild(tog);
            auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
            lbl->setScale(0.4f);
            lbl->setAnchorPoint({ 0.f, 0.5f });
            lbl->setPosition({ pos.x + 22.f, pos.y });
            m_tabContainer->addChild(lbl);
        };

        if (tab == 0) {
            m_statusLabel = CCLabelBMFont::create("", "goldFont.fnt");
            m_statusLabel->setScale(0.52f);
            m_statusLabel->setPosition({ winSize.width / 2.f, winSize.height - 76.f });
            m_tabContainer->addChild(m_statusLabel);

            addBtn("Off", "GJ_button_06.png", 0.7f, { winSize.width / 2.f - 95.f, winSize.height - 110.f }, menu_selector(UniversalBotPopup::onSetOff));
            addBtn("Record", "GJ_button_01.png", 0.7f, { winSize.width / 2.f, winSize.height - 110.f }, menu_selector(UniversalBotPopup::onSetRecord));
            addBtn("Play", "GJ_button_02.png", 0.7f, { winSize.width / 2.f + 95.f, winSize.height - 110.f }, menu_selector(UniversalBotPopup::onSetPlay));

            addToggle("Frame Adv", mgr.frameAdvance, { winSize.width / 2.f - 115.f, winSize.height - 152.f }, menu_selector(UniversalBotPopup::onToggleFrameAdvance));
            addBtn("Speed", "GJ_button_04.png", 0.6f, { winSize.width / 2.f + 25.f, winSize.height - 152.f }, menu_selector(UniversalBotPopup::onCycleSpeed));

            m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_speedLabel->setScale(0.42f);
            m_speedLabel->setPosition({ winSize.width / 2.f + 105.f, winSize.height - 152.f });
            m_tabContainer->addChild(m_speedLabel);

            addBtn("Export", "GJ_button_01.png", 0.65f, { winSize.width / 2.f - 95.f, 34.f }, menu_selector(UniversalBotPopup::onExport));
            addBtn("Load", "GJ_button_02.png", 0.65f, { winSize.width / 2.f, 34.f }, menu_selector(UniversalBotPopup::onImport));
            addBtn("Clear", "GJ_button_06.png", 0.65f, { winSize.width / 2.f + 95.f, 34.f }, menu_selector(UniversalBotPopup::onClear));
            this->refreshLabels();
        } else if (tab == 1) {
            addToggle("Auto Low Detail Mode (LDM)", mgr.autoLDM, { winSize.width / 2.f - 125.f, winSize.height - 95.f }, menu_selector(UniversalBotPopup::onToggleLDM));
            addToggle("Disable Camera Shake", mgr.disableShake, { winSize.width / 2.f - 125.f, winSize.height - 135.f }, menu_selector(UniversalBotPopup::onToggleShake));
            addToggle("Safe Mode (No Progress)", mgr.safeMode, { winSize.width / 2.f - 125.f, winSize.height - 175.f }, menu_selector(UniversalBotPopup::onToggleSafeMode));
        } else {
            auto title = CCLabelBMFont::create("UniversalBot v0.3.0 by Luna5941GamerYT", "goldFont.fnt");
            title->setScale(0.55f);
            title->setPosition({ winSize.width / 2.f, winSize.height - 90.f });
            m_tabContainer->addChild(title);

            addBtn("Mod Settings", "GJ_button_01.png", 0.68f, { winSize.width / 2.f, winSize.height - 140.f }, menu_selector(UniversalBotPopup::onOpenGeodeSettings));
            addBtn("Changelog", "GJ_button_02.png", 0.65f, { winSize.width / 2.f - 75.f, 38.f }, menu_selector(UniversalBotPopup::onShowChangelog));
            addBtn("About Mod", "GJ_button_04.png", 0.65f, { winSize.width / 2.f + 75.f, 38.f }, menu_selector(UniversalBotPopup::onShowAbout));
        }
    }

    void refreshLabels() {
        auto& mgr = MacroManager::get();
        if (m_statusLabel) {
            const char* modeStr = mgr.state == BotState::Record ? "RECORDING" : (mgr.state == BotState::Playback ? "PLAYBACK" : "OFF");
            m_statusLabel->setString(fmt::format("Mode: {} | Actions: {} | Tick: {}", modeStr, mgr.inputs.size(), mgr.currentTick).c_str());
        }
        if (m_speedLabel) m_speedLabel->setString(fmt::format("{:.2f}x", mgr.speedhack).c_str());
    }

    void onTabBot(CCObject*) { this->buildTab(0); }
    void onTabVisuals(CCObject*) { this->buildTab(1); }
    void onTabInfo(CCObject*) { this->buildTab(2); }
    void onSetOff(CCObject*) { MacroManager::get().state = BotState::Off; this->refreshLabels(); }
    void onSetRecord(CCObject*) { MacroManager::get().state = BotState::Record; this->refreshLabels(); }
    void onSetPlay(CCObject*) { auto& m = MacroManager::get(); m.playbackIndex = 0; m.state = BotState::Playback; this->refreshLabels(); }
    void onToggleFrameAdvance(CCObject*) { auto& m = MacroManager::get(); m.frameAdvance = !m.frameAdvance; m.advanceFramesQueued = 0; }
    void onCycleSpeed(CCObject*) { auto& m = MacroManager::get(); m.speedhack = m.speedhack >= 1.0f ? 0.5f : (m.speedhack >= 0.5f ? 0.25f : 1.0f); this->refreshLabels(); }
    void onToggleLDM(CCObject*) { auto& m = MacroManager::get(); m.autoLDM = !m.autoLDM; m.saveSettings(); if (auto pl = PlayLayer::get(); pl && pl->m_level) pl->m_level->m_lowDetailModeToggled = m.autoLDM; }
    void onToggleShake(CCObject*) { auto& m = MacroManager::get(); m.disableShake = !m.disableShake; m.saveSettings(); if (auto pl = PlayLayer::get(); pl && pl->m_level) pl->m_level->m_disableShakeToggled = m.disableShake; }
    void onToggleSafeMode(CCObject*) { auto& m = MacroManager::get(); m.safeMode = !m.safeMode; m.saveSettings(); }
    void onOpenGeodeSettings(CCObject*) { geode::openSettingsPopup(Mod::get()); }
    void onShowChangelog(CCObject*) { FLAlertLayer::create("Changelog v0.3.0", "- Single UBOT pause button\n- Bot, Visuals, Settings & Info tabs\n- Auto-LDM, No Shake, Safe Mode, Frame Adv & Speedhack", "OK")->show(); }
    void onShowAbout(CCObject*) { FLAlertLayer::create("About UniversalBot", "Created by Luna5941GamerYT.\n240 TPS Cross-Version Bot & Visual Suite for GD 2.2091.", "OK")->show(); }
    void onExport(CCObject*) { auto pl = PlayLayer::get(); std::string n = pl && pl->m_level ? pl->m_level->m_levelName : "custom_macro"; if (MacroManager::get().exportMacro(n)) FLAlertLayer::create("Exported", "Saved " + n + ".ubot.json!", "OK")->show(); }
    void onImport(CCObject*) { auto pl = PlayLayer::get(); std::string n = pl && pl->m_level ? pl->m_level->m_levelName : "custom_macro"; if (MacroManager::get().importMacro(n + ".ubot.json")) { MacroManager::get().state = BotState::Playback; this->refreshLabels(); FLAlertLayer::create("Loaded", "Loaded " + n + ".ubot.json!", "OK")->show(); } else FLAlertLayer::create("Not Found", "No saved macro found.", "OK")->show(); }
    void onClear(CCObject*) { auto& m = MacroManager::get(); m.inputs.clear(); m.resetTick(); this->refreshLabels(); }

public:
    static UniversalBotPopup* create() {
        auto ret = new UniversalBotPopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(BotPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (auto leftMenu = this->getChildByID("left-button-menu")) {
            auto lbl = CCLabelBMFont::create("UBOT", "bigFont.fnt");
            lbl->setScale(0.38f);
            auto btn = CCMenuItemSpriteExtra::create(CircleButtonSprite::create(lbl, CircleBaseColor::DarkPurple, CircleBaseSize::Medium), this, menu_selector(BotPauseLayer::onOpenBotMenu));
            btn->setID("universalbot-menu-btn"_spr);
            leftMenu->addChild(btn);
            leftMenu->updateLayout();
        }
    }
    void onOpenBotMenu(CCObject*) { UniversalBotPopup::create()->show(); }
};
