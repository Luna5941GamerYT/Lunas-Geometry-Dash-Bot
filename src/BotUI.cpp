#include "BotUI.hpp"
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include "MacroManager.hpp"

using namespace geode::prelude;

// ============================================================================
// ExportMacroPopup (v0.3.1 Dedicated Export UI)
// ============================================================================

bool ExportMacroPopup::init() {
    if (!Popup::init(340.f, 235.f, "GJ_square01.png")) return false;
    this->setTitle("Export Macro (v0.3.1)");

    auto winSize = m_mainLayer->getContentSize();
    float centerX = winSize.width / 2.f;
    auto& mgr = MacroManager::get();

    // Default macro name from current level or previous metadata
    std::string defaultName = mgr.metadata.name;
    if (defaultName.empty()) {
        if (auto pl = PlayLayer::get(); pl && pl->m_level) {
            defaultName = pl->m_level->m_levelName;
        } else {
            defaultName = "custom_macro";
        }
    }

    // Default author name from GD account or previous metadata
    std::string defaultAuthor = mgr.metadata.author;
    if (defaultAuthor.empty()) {
        if (auto gjm = GJAccountManager::sharedState(); gjm && !gjm->m_username.empty()) {
            defaultAuthor = gjm->m_username;
        }
    }

    auto addFieldLabel = [&](const char* text, float y) {
        auto lbl = CCLabelBMFont::create(text, "goldFont.fnt");
        lbl->setScale(0.42f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ centerX - 135.f, y });
        m_mainLayer->addChild(lbl);
    };

    // Macro File Name
    addFieldLabel("Macro File Name:", winSize.height - 46.f);
    m_nameInput = TextInput::create(270.f, "Enter macro file name...");
    m_nameInput->setPosition({ centerX, winSize.height - 68.f });
    m_nameInput->setString(defaultName);
    m_mainLayer->addChild(m_nameInput);

    // Author Name
    addFieldLabel("Author Name:", winSize.height - 94.f);
    m_authorInput = TextInput::create(270.f, "Enter author name...");
    m_authorInput->setPosition({ centerX, winSize.height - 116.f });
    m_authorInput->setString(defaultAuthor);
    m_mainLayer->addChild(m_authorInput);

    // Macro Description
    addFieldLabel("Description:", winSize.height - 142.f);
    m_descInput = TextInput::create(270.f, "Enter macro description...");
    m_descInput->setPosition({ centerX, winSize.height - 164.f });
    if (!mgr.metadata.description.empty()) {
        m_descInput->setString(mgr.metadata.description);
    }
    m_mainLayer->addChild(m_descInput);

    // Two Export Buttons: .gdr and .gdr2
    auto menu = CCMenu::create();
    menu->setPosition({ centerX, 34.f });
    m_mainLayer->addChild(menu);

    auto gdrBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Export .gdr", "goldFont.fnt", "GJ_button_01.png", 0.68f),
        this,
        menu_selector(ExportMacroPopup::onExportGdr)
    );
    gdrBtn->setPosition({ -74.f, 0.f });
    menu->addChild(gdrBtn);

    auto gdr2Btn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Export .gdr2", "goldFont.fnt", "GJ_button_02.png", 0.68f),
        this,
        menu_selector(ExportMacroPopup::onExportGdr2)
    );
    gdr2Btn->setPosition({ 74.f, 0.f });
    menu->addChild(gdr2Btn);

    return true;
}

void ExportMacroPopup::performExport(bool isGdr2) {
    auto& mgr = MacroManager::get();
    if (mgr.inputs.empty()) {
        FLAlertLayer::create("Empty Macro", "Record some inputs before exporting a macro!", "OK")->show();
        return;
    }

    MacroMetadata meta;
    meta.name = m_nameInput->getString();
    meta.author = m_authorInput->getString();
    meta.description = m_descInput->getString();
    meta.framerate = 240.0f;

    std::string safeName = mgr.sanitizeFilename(meta.name);
    std::string ext = isGdr2 ? ".gdr2" : ".gdr";

    if (mgr.exportMacroGDR(meta, isGdr2)) {
        FLAlertLayer::create(
            "Macro Exported",
            fmt::format(
                "Saved <cg>{}{}</c>\nAuthor: {}\nInputs: {}",
                safeName,
                ext,
                meta.author.empty() ? "Unknown" : meta.author,
                mgr.inputs.size()
            ),
            "OK"
        )->show();
        this->onClose(nullptr);
    } else {
        FLAlertLayer::create("Export Failed", "Could not save the macro file to storage.", "OK")->show();
    }
}

void ExportMacroPopup::onExportGdr(CCObject*) {
    this->performExport(false);
}

void ExportMacroPopup::onExportGdr2(CCObject*) {
    this->performExport(true);
}

ExportMacroPopup* ExportMacroPopup::create() {
    auto ret = new ExportMacroPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

// ============================================================================
// UniversalBotPopup
// ============================================================================

bool UniversalBotPopup::init() {
    if (!Popup::init(385.f, 275.f, "GJ_square01.png")) return false;
    this->setTitle("UniversalBot v0.3.1");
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

void UniversalBotPopup::buildTab(int tab) {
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
        auto tog = CCMenuItemToggler::createWithStandardSprites(this, cb, 0.70f);
        tog->toggle(val);
        tog->setPosition(pos);
        menu->addChild(tog);
        auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
        lbl->setScale(0.38f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ pos.x + 20.f, pos.y });
        m_tabContainer->addChild(lbl);
    };

    if (tab == 0) {
        m_statusLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_statusLabel->setScale(0.50f);
        m_statusLabel->setPosition({ winSize.width / 2.f, winSize.height - 74.f });
        m_tabContainer->addChild(m_statusLabel);

        addBtn("Off", "GJ_button_06.png", 0.68f, { winSize.width / 2.f - 95.f, winSize.height - 106.f }, menu_selector(UniversalBotPopup::onSetOff));
        addBtn("Record", "GJ_button_01.png", 0.68f, { winSize.width / 2.f, winSize.height - 106.f }, menu_selector(UniversalBotPopup::onSetRecord));
        addBtn("Play", "GJ_button_02.png", 0.68f, { winSize.width / 2.f + 95.f, winSize.height - 106.f }, menu_selector(UniversalBotPopup::onSetPlay));

        addToggle("Frame Adv", mgr.frameAdvance, { winSize.width / 2.f - 125.f, winSize.height - 144.f }, menu_selector(UniversalBotPopup::onToggleFrameAdvance));
        addBtn("Speed", "GJ_button_04.png", 0.58f, { winSize.width / 2.f + 30.f, winSize.height - 144.f }, menu_selector(UniversalBotPopup::onCycleSpeed));

        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.42f);
        m_speedLabel->setPosition({ winSize.width / 2.f + 105.f, winSize.height - 144.f });
        m_tabContainer->addChild(m_speedLabel);

        addToggle("Disable Inputs on Playback", mgr.blockPlaybackInputs, { winSize.width / 2.f - 125.f, winSize.height - 178.f }, menu_selector(UniversalBotPopup::onToggleBlockInputs));

        addBtn("Export", "GJ_button_01.png", 0.65f, { winSize.width / 2.f - 95.f, 34.f }, menu_selector(UniversalBotPopup::onExport));
        addBtn("Load", "GJ_button_02.png", 0.65f, { winSize.width / 2.f, 34.f }, menu_selector(UniversalBotPopup::onImport));
        addBtn("Clear", "GJ_button_06.png", 0.65f, { winSize.width / 2.f + 95.f, 34.f }, menu_selector(UniversalBotPopup::onClear));
        this->refreshLabels();
    } else if (tab == 1) {
        addToggle("Auto Low Detail Mode (LDM)", mgr.autoLDM, { winSize.width / 2.f - 125.f, winSize.height - 95.f }, menu_selector(UniversalBotPopup::onToggleLDM));
        addToggle("Disable Camera Shake", mgr.disableShake, { winSize.width / 2.f - 125.f, winSize.height - 135.f }, menu_selector(UniversalBotPopup::onToggleShake));
        addToggle("Safe Mode (No Progress)", mgr.safeMode, { winSize.width / 2.f - 125.f, winSize.height - 175.f }, menu_selector(UniversalBotPopup::onToggleSafeMode));
    } else {
        auto title = CCLabelBMFont::create("UniversalBot v0.3.1 by Luna5941GamerYT", "goldFont.fnt");
        title->setScale(0.55f);
        title->setPosition({ winSize.width / 2.f, winSize.height - 90.f });
        m_tabContainer->addChild(title);

        addBtn("Mod Settings", "GJ_button_01.png", 0.68f, { winSize.width / 2.f, winSize.height - 140.f }, menu_selector(UniversalBotPopup::onOpenGeodeSettings));
        addBtn("Changelog", "GJ_button_02.png", 0.65f, { winSize.width / 2.f - 75.f, 38.f }, menu_selector(UniversalBotPopup::onShowChangelog));
        addBtn("About Mod", "GJ_button_04.png", 0.65f, { winSize.width / 2.f + 75.f, 38.f }, menu_selector(UniversalBotPopup::onShowAbout));
    }
}

void UniversalBotPopup::refreshLabels() {
    auto& mgr = MacroManager::get();
    if (m_statusLabel) {
        const char* modeStr = mgr.state == BotState::Record ? "RECORDING" : (mgr.state == BotState::Playback ? "PLAYBACK" : "OFF");
        m_statusLabel->setString(fmt::format("Mode: {} | Actions: {} | Tick: {}", modeStr, mgr.inputs.size(), mgr.currentTick).c_str());
    }
    if (m_speedLabel) m_speedLabel->setString(fmt::format("{:.2f}x", mgr.speedhack).c_str());
}

void UniversalBotPopup::onTabBot(CCObject*) { this->buildTab(0); }
void UniversalBotPopup::onTabVisuals(CCObject*) { this->buildTab(1); }
void UniversalBotPopup::onTabInfo(CCObject*) { this->buildTab(2); }
void UniversalBotPopup::onSetOff(CCObject*) {
    auto& m = MacroManager::get();
    m.state = BotState::Off;
    m.releaseAllButtons();
    this->refreshLabels();
}
void UniversalBotPopup::onSetRecord(CCObject*) {
    auto& m = MacroManager::get();
    m.releaseAllButtons();
    m.state = BotState::Record;
    this->refreshLabels();
}
void UniversalBotPopup::onSetPlay(CCObject*) {
    auto& m = MacroManager::get();
    m.releaseAllButtons();
    m.playbackIndex = 0;
    m.state = BotState::Playback;
    this->refreshLabels();
}
void UniversalBotPopup::onToggleBlockInputs(CCObject*) {
    auto& m = MacroManager::get();
    m.blockPlaybackInputs = !m.blockPlaybackInputs;
    m.saveSettings();
}
void UniversalBotPopup::onToggleFrameAdvance(CCObject*) { auto& m = MacroManager::get(); m.frameAdvance = !m.frameAdvance; m.advanceFramesQueued = 0; }
void UniversalBotPopup::onCycleSpeed(CCObject*) { auto& m = MacroManager::get(); m.speedhack = m.speedhack >= 1.0f ? 0.5f : (m.speedhack >= 0.5f ? 0.25f : 1.0f); this->refreshLabels(); }
void UniversalBotPopup::onToggleLDM(CCObject*) { auto& m = MacroManager::get(); m.autoLDM = !m.autoLDM; m.saveSettings(); if (auto pl = PlayLayer::get(); pl && pl->m_level) pl->m_level->m_lowDetailModeToggled = m.autoLDM; }
void UniversalBotPopup::onToggleShake(CCObject*) { auto& m = MacroManager::get(); m.disableShake = !m.disableShake; m.saveSettings(); if (auto pl = PlayLayer::get(); pl && pl->m_level) pl->m_level->m_disableShakeToggled = m.disableShake; }
void UniversalBotPopup::onToggleSafeMode(CCObject*) { auto& m = MacroManager::get(); m.safeMode = !m.safeMode; m.saveSettings(); }
void UniversalBotPopup::onOpenGeodeSettings(CCObject*) { geode::openSettingsPopup(Mod::get()); }
void UniversalBotPopup::onShowChangelog(CCObject*) {
    FLAlertLayer::create(
        "Changelog v0.3.1",
        "- Dedicated Export UI (Name, Author, Description)\n"
        "- Export to .gdr and .gdr2 buttons\n"
        "- Disable Inputs During Playback toggle\n"
        "- Fixed stuck inputs & checkpoint/restart tick bugs",
        "OK"
    )->show();
}
void UniversalBotPopup::onShowAbout(CCObject*) { FLAlertLayer::create("About UniversalBot", "Created by Luna5941GamerYT.\n240 TPS Cross-Version Bot & Visual Suite for GD 2.2091.", "OK")->show(); }
void UniversalBotPopup::onExport(CCObject*) {
    if (auto popup = ExportMacroPopup::create()) {
        popup->show();
    }
}
void UniversalBotPopup::onImport(CCObject*) {
    auto& mgr = MacroManager::get();
    auto pl = PlayLayer::get();
    std::string levelName = pl && pl->m_level ? pl->m_level->m_levelName : "custom_macro";

    // Try last exported name first, then level name
    bool loaded = false;
    if (!mgr.metadata.name.empty()) {
        loaded = mgr.importMacroAuto(mgr.metadata.name);
    }
    if (!loaded) {
        loaded = mgr.importMacroAuto(levelName);
    }

    if (loaded) {
        mgr.releaseAllButtons();
        mgr.state = BotState::Playback;
        this->refreshLabels();
        FLAlertLayer::create(
            "Macro Loaded",
            fmt::format(
                "Loaded <cg>{}</c>\nAuthor: {}\nDescription: {}\nActions: {}",
                mgr.metadata.name,
                mgr.metadata.author.empty() ? "Unknown" : mgr.metadata.author,
                mgr.metadata.description.empty() ? "None" : mgr.metadata.description,
                mgr.inputs.size()
            ),
            "OK"
        )->show();
    } else {
        FLAlertLayer::create("Not Found", fmt::format("No saved .gdr or .gdr2 macro found for '{}'.", levelName), "OK")->show();
    }
}
void UniversalBotPopup::onClear(CCObject*) {
    auto& m = MacroManager::get();
    m.inputs.clear();
    m.resetTick();
    this->refreshLabels();
}

UniversalBotPopup* UniversalBotPopup::create() {
    auto ret = new UniversalBotPopup();
    if (ret && ret->init()) { ret->autorelease(); return ret; }
    CC_SAFE_DELETE(ret);
    return nullptr;
}
