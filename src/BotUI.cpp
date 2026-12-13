#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/UILayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include "MacroManager.hpp"

using namespace geode::prelude;

class UniversalBotPopup : public geode::Popup {
protected:
    int m_currentTab = 0;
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

        auto botTab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Bot", "goldFont.fnt", "GJ_button_01.png", 0.6f),
            this, menu_selector(UniversalBotPopup::onTabBot)
        );
        auto visTab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Visuals", "goldFont.fnt", "GJ_button_02.png", 0.6f),
            this, menu_selector(UniversalBotPopup::onTabVisuals)
        );
        auto infoTab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Settings & Info", "goldFont.fnt", "GJ_button_04.png", 0.6f),
            this, menu_selector(UniversalBotPopup::onTabInfo)
        );

        tabMenu->addChild(botTab);
        tabMenu->addChild(visTab);
        tabMenu->addChild(infoTab);
        tabMenu->updateLayout();

        m_tabContainer = CCNode::create();
        m_tabContainer->setContentSize(winSize);
        m_mainLayer->addChild(m_tabContainer);

        this->buildTab(0);
        return true;
    }

    void buildTab(int tab) {
        m_currentTab = tab;
        m_tabContainer->removeAllChildren();
        m_statusLabel = nullptr;
        m_speedLabel = nullptr;

        auto& mgr = MacroManager::get();
        auto winSize = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_tabContainer->addChild(menu);

        if (tab == 0) {
            m_statusLabel = CCLabelBMFont::create("", "goldFont.fnt");
            m_statusLabel->setScale(0.52f);
            m_statusLabel->setPosition({ winSize.width / 2.f, winSize.height - 76.f });
            m_tabContainer->addChild(m_statusLabel);

            auto offBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Off", "goldFont.fnt", "GJ_button_06.png", 0.7f),
                this, menu_selector(UniversalBotPopup::onSetOff)
            );
            offBtn->setPosition({ winSize.width / 2.f - 95.f, winSize.height - 110.f });
            menu->addChild(offBtn);

            auto recBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Record", "goldFont.fnt", "GJ_button_01.png", 0.7f),
                this, menu_selector(UniversalBotPopup::onSetRecord)
            );
            recBtn->setPosition({ winSize.width / 2.f, winSize.height - 110.f });
            menu->addChild(recBtn);

            auto playBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Play", "goldFont.fnt", "GJ_button_02.png", 0.7f),
                this, menu_selector(UniversalBotPopup::onSetPlay)
            );
            playBtn->setPosition({ winSize.width / 2.f + 95.f, winSize.height - 110.f });
            menu->addChild(playBtn);

            auto frameToggle = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(UniversalBotPopup::onToggleFrameAdvance), 0.7f
            );
            frameToggle->toggle(mgr.frameAdvance);
            frameToggle->setPosition({ winSize.width / 2.f - 115.f, winSize.height - 152.f });
            menu->addChild(frameToggle);

            auto frameLbl = CCLabelBMFont::create("Frame Adv", "bigFont.fnt");
            frameLbl->setScale(0.4f);
            frameLbl->setAnchorPoint({ 0.f, 0.5f });
            frameLbl->setPosition({ winSize.width / 2.f - 95.f, winSize.height - 152.f });
            m_tabContainer->addChild(frameLbl);

            auto speedBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Speed", "goldFont.fnt", "GJ_button_04.png", 0.6f),
                this, menu_selector(UniversalBotPopup::onCycleSpeed)
            );
            speedBtn->setPosition({ winSize.width / 2.f + 25.f, winSize.height - 152.f });
            menu->addChild(speedBtn);

            m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_speedLabel->setScale(0.42f);
            m_speedLabel->setPosition({ winSize.width / 2.f + 105.f, winSize.height - 152.f });
            m_tabContainer->addChild(m_speedLabel);

            auto expBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Export", "goldFont.fnt", "GJ_button_01.png", 0.65f),
                this, menu_selector(UniversalBotPopup::onExport)
            );
            expBtn->setPosition({ winSize.width / 2.f - 95.f, 34.f });
            menu->addChild(expBtn);

            auto impBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Load", "goldFont.fnt", "GJ_button_02.png", 0.65f),
                this, menu_selector(UniversalBotPopup::onImport)
            );
            impBtn->setPosition({ winSize.width / 2.f, 34.f });
            menu->addChild(impBtn);

            auto clrBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Clear", "goldFont.fnt", "GJ_button_06.png", 0.65f),
                this, menu_selector(UniversalBotPopup::onClear)
            );
            clrBtn->setPosition({ winSize.width / 2.f + 95.f, 34.f });
            menu->addChild(clrBtn);

            this->refreshLabels();
        }
        else if (tab == 1) {
            auto ldmToggle = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(UniversalBotPopup::onToggleLDM), 0.75f
            );
            ldmToggle->toggle(mgr.autoLDM);
            ldmToggle->setPosition({ winSize.width / 2.f - 115.f, winSize.height - 95.f });
            menu->addChild(ldmToggle);

            auto ldmLbl = CCLabelBMFont::create("Auto Low Detail Mode (LDM)", "bigFont.fnt");
            ldmLbl->setScale(0.42f);
            ldmLbl->setAnchorPoint({ 0.f, 0.5f });
            ldmLbl->setPosition({ winSize.width / 2.f - 90.f, winSize.height - 95.f });
            m_tabContainer->addChild(ldmLbl);

            auto shakeToggle = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(UniversalBotPopup::onToggleShake), 0.75f
            );
            shakeToggle->toggle(mgr.disableShake);
            shakeToggle->setPosition({ winSize.width / 2.f - 115.f, winSize.height - 135.f });
            menu->addChild(shakeToggle);

            auto shakeLbl = CCLabelBMFont::create("Disable Camera Shake", "bigFont.fnt");
            shakeLbl->setScale(0.42f);
            shakeLbl->setAnchorPoint({ 0.f, 0.5f });
            shakeLbl->setPosition({ winSize.width / 2.f - 90.f, winSize.height - 135.f });
            m_tabContainer->addChild(shakeLbl);

            auto safeToggle = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(UniversalBotPopup::onToggleSafeMode), 0.75f
            );
            safeToggle->toggle(mgr.safeMode);
            safeToggle->setPosition({ winSize.width / 2.f - 115.f, winSize.height - 175.f });
            menu->addChild(safeToggle);

            auto safeLbl = CCLabelBMFont::create("Safe Mode (No Leaderboard Progress)", "bigFont.fnt");
            safeLbl->setScale(0.42f);
            safeLbl->setAnchorPoint({ 0.f, 0.5f });
            safeLbl->setPosition({ winSize.width / 2.f - 90.f, winSize.height - 175.f });
            m_tabContainer->addChild(safeLbl);
        }
        else {
            auto aboutText = CCLabelBMFont::create("UniversalBot v0.3.0 by Luna5941GamerYT", "goldFont.fnt");
            aboutText->setScale(0.55f);
            aboutText->setPosition({ winSize.width / 2.f, winSize.height - 88.f });
            m_tabContainer->addChild(aboutText);

            auto subText = CCLabelBMFont::create("240 TPS Cross-Version Bot & Visual Suite", "bigFont.fnt");
            subText->setScale(0.38f);
            subText->setPosition({ winSize.width / 2.f, winSize.height - 112.f });
            m_tabContainer->addChild(subText);

            auto settingsBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Mod Settings", "goldFont.fnt", "GJ_button_01.png", 0.68f),
                this, menu_selector(UniversalBotPopup::onOpenGeodeSettings)
            );
            settingsBtn->setPosition({ winSize.width / 2.f, winSize.height - 152.f });
            menu->addChild(settingsBtn);

            auto changelogBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Changelog", "goldFont.fnt", "GJ_button_02.png", 0.65f),
                this, menu_selector(UniversalBotPopup::onShowChangelog)
            );
            changelogBtn->setPosition({ winSize.width / 2.f - 75.f, 38.f });
            menu->addChild(changelogBtn);

            auto aboutBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("About Mod", "goldFont.fnt", "GJ_button_04.png", 0.65f),
                this, menu_selector(UniversalBotPopup::onShowAbout)
            );
            aboutBtn->setPosition({ winSize.width / 2.f + 75.f, 38.f });
            menu->addChild(aboutBtn);
        }
    }

    void refreshLabels() {
        auto& mgr = MacroManager::get();
        if (m_statusLabel) {
            std::string modeStr = "OFF";
            if (mgr.state == BotState::Record) modeStr = "RECORDING";
