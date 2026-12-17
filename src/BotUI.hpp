#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

class ExportMacroPopup : public geode::Popup {
protected:
    geode::TextInput* m_nameInput = nullptr;
    geode::TextInput* m_authorInput = nullptr;
    geode::TextInput* m_descInput = nullptr;

    bool setup();
    void performExport(bool isGdr2);
    void onExportGdr(cocos2d::CCObject*);
    void onExportGdr2(cocos2d::CCObject*);

public:
    static ExportMacroPopup* create();
};

class UniversalBotPopup : public geode::Popup {
protected:
    cocos2d::CCNode* m_tabContainer = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    cocos2d::CCLabelBMFont* m_speedLabel = nullptr;
    cocos2d::CCLabelBMFont* m_tpsLabel = nullptr;
    geode::TextInput* m_speedInput = nullptr;
    geode::TextInput* m_tpsInput = nullptr;

    bool setup();
    void buildTab(int tab);
    void refreshLabels();

    void onTabBot(cocos2d::CCObject*);
    void onTabVisuals(cocos2d::CCObject*);
    void onTabInfo(cocos2d::CCObject*);
    void onSetOff(cocos2d::CCObject*);
    void onSetRecord(cocos2d::CCObject*);
    void onSetPlay(cocos2d::CCObject*);
    void onToggleBlockInputs(cocos2d::CCObject*);
    void onToggleFrameAdvance(cocos2d::CCObject*);
    void onApplySpeedInput(cocos2d::CCObject*);
    void onApplyTPSInput(cocos2d::CCObject*);
    void onCycleSpeed(cocos2d::CCObject*);
    void onCycleTPS(cocos2d::CCObject*);
    void onToggleSpeedAudio(cocos2d::CCObject*);
    void onToggleNoclip(cocos2d::CCObject*);
    void onToggleTrajectory(cocos2d::CCObject*);
    void onToggleLDM(cocos2d::CCObject*);
    void onToggleShake(cocos2d::CCObject*);
    void onToggleSafeMode(cocos2d::CCObject*);
    void onOpenGeodeSettings(cocos2d::CCObject*);
    void onShowChangelog(cocos2d::CCObject*);
    void onShowAbout(cocos2d::CCObject*);
    void onExport(cocos2d::CCObject*);
    void onImport(cocos2d::CCObject*);
    void onClear(cocos2d::CCObject*);

public:
    static UniversalBotPopup* create();
};
