#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

class UniversalBotPopup : public geode::Popup {
protected:
    cocos2d::CCNode* m_tabContainer = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    cocos2d::CCLabelBMFont* m_speedLabel = nullptr;

    bool init() override;
    void buildTab(int tab);
    void refreshLabels();

    void onTabBot(cocos2d::CCObject*);
    void onTabVisuals(cocos2d::CCObject*);
    void onTabInfo(cocos2d::CCObject*);
    void onSetOff(cocos2d::CCObject*);
    void onSetRecord(cocos2d::CCObject*);
    void onSetPlay(cocos2d::CCObject*);
    void onToggleFrameAdvance(cocos2d::CCObject*);
    void onCycleSpeed(cocos2d::CCObject*);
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
