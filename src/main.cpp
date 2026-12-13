#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include "MacroManager.hpp"

using namespace geode::prelude;

class UniversalBotPopup : public geode::Popup {
public:
    static UniversalBotPopup* create();
};

static std::vector<uint64_t> g_checkpointTicks;

$execute {
    MacroManager::get().loadSettings();
}

class $modify(UniversalScheduler, CCScheduler) {
    void update(float dt) {
        auto& mgr = MacroManager::get();
        if (PlayLayer::get() && !PlayLayer::get()->m_isPaused) {
            if (mgr.frameAdvance) {
                if (mgr.advanceFramesQueued <= 0) return;
                mgr.advanceFramesQueued--;
                dt = 1.0f / 240.0f;
            } else if (mgr.speedhack != 1.0f && mgr.speedhack > 0.05f) {
                dt *= mgr.speedhack;
            }
        }
        CCScheduler::update(dt);
    }
};

class $modify(UniversalGameLayer, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        auto& mgr = MacroManager::get();

        if (mgr.state == BotState::Playback) {
            while (mgr.playbackIndex < mgr.inputs.size() &&
                   mgr.inputs[mgr.playbackIndex].tick <= mgr.currentTick) {
                const auto& act = mgr.inputs[mgr.playbackIndex];
                GJBaseGameLayer::handleButton(act.down, act.button, act.isPlayer1);
                mgr.playbackIndex++;
            }
        }

        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        mgr.currentTick++;
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        MacroManager::get().recordInput(button, down, isPlayer1);
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (MacroManager::get().disableShake) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

class $modify(UniversalPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        auto& mgr = MacroManager::get();
        if (level) {
            if (mgr.autoLDM) level->m_lowDetailModeToggled = true;
            if (mgr.disableShake) level->m_disableShakeToggled = true;
        }
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        g_checkpointTicks.clear();
        MacroManager::get().resetTick();
    }

    void storeCheckpoint(CheckpointObject* cp) {
        PlayLayer::storeCheckpoint(cp);
        g_checkpointTicks.push_back(MacroManager::get().currentTick);
    }

    void loadFromCheckpoint(CheckpointObject* cp) {
        PlayLayer::loadFromCheckpoint(cp);
        if (!g_checkpointTicks.empty()) {
            uint64_t restoredTick = g_checkpointTicks.back();
            MacroManager::get().currentTick = restoredTick;
            MacroManager::get().trimAfterTick(restoredTick);
        }
    }

    void levelComplete() {
        auto& mgr = MacroManager::get();
        if (mgr.safeMode && (mgr.state == BotState::Playback || mgr.state == BotState::Pathfinding)) {
            this->resetLevel();
            return;
        }
        PlayLayer::levelComplete();
    }
};

class $modify(UniversalPauseButtonLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto lbl = CCLabelBMFont::create("UBOT", "bigFont.fnt");
        lbl->setScale(0.38f);
        auto btn = CCMenuItemSpriteExtra::create(
            CircleButtonSprite::create(lbl, CircleBaseColor::DarkPurple, CircleBaseSize::Medium),
            this,
            menu_selector(UniversalPauseButtonLayer::onOpenUniversalBot)
        );
        btn->setID("universalbot-pause-btn"_spr);

        if (auto leftMenu = this->getChildByID("left-button-menu")) {
            leftMenu->addChild(btn);
            leftMenu->updateLayout();
        } else {
            auto winSize = CCDirector::get()->getWinSize();
            auto menu = CCMenu::create();
            menu->setPosition({ 36.f, winSize.height / 2.f - 52.f });
            menu->addChild(btn);
            this->addChild(menu, 999);
        }
    }

    void onOpenUniversalBot(CCObject*) {
        if (auto popup = UniversalBotPopup::create()) {
            popup->show();
        }
    }
};
