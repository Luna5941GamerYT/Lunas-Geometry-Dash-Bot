#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <vector>
#include "MacroManager.hpp"
#include "BotUI.hpp"

using namespace geode::prelude;

static std::vector<uint64_t> g_checkpointTicks;
static CCDrawNode* g_trajectoryNode = nullptr;

$execute {
    MacroManager::get().loadSettings();
}

static void updateTrajectoryPreview(PlayLayer* pl) {
    auto& mgr = MacroManager::get();
    if (!pl || !pl->m_player1) return;

    if (!mgr.showTrajectory) {
        if (g_trajectoryNode) g_trajectoryNode->clear();
        return;
    }

    if (!g_trajectoryNode) {
        g_trajectoryNode = CCDrawNode::create();
        g_trajectoryNode->setID("universalbot-trajectory"_spr);
        pl->addChild(g_trajectoryNode, 999);
    }

    g_trajectoryNode->clear();

    CCPoint pos = pl->m_player1->getPosition();
    float velY = static_cast<float>(pl->m_player1->m_yVelocity);
    float velX = pl->m_player1->m_playerSpeed * 10.4f;
    float gravity = 0.6f * (pl->m_player1->m_isUpsideDown ? -1.f : 1.f);
    float stepDt = 1.0f / std::max(60.0f, mgr.tps);

    for (int i = 1; i <= 28; ++i) {
        float t = stepDt * static_cast<float>(i) * 18.0f;
        float px = pos.x + velX * t;
        float py = pos.y + velY * t - 0.5f * gravity * t * t;
        float alpha = std::max(0.12f, 0.85f - static_cast<float>(i) * 0.025f);
        g_trajectoryNode->drawDot({ px, py }, 2.2f, { 0.2f, 0.9f, 1.0f, alpha });
    }
}

class $modify(UniversalScheduler, CCScheduler) {
    void update(float dt) {
        auto& mgr = MacroManager::get();
        if (PlayLayer::get() && !PlayLayer::get()->m_isPaused) {
            if (mgr.frameAdvance) {
                if (mgr.advanceFramesQueued <= 0) {
                    mgr.applySpeedhackAudio();
                    return;
                }
                mgr.advanceFramesQueued--;
                dt = 1.0f / std::max(10.0f, mgr.tps);
            } else if (mgr.speedhack != 1.0f && mgr.speedhack > 0.01f) {
                dt *= mgr.speedhack;
            }
        }
        CCScheduler::update(dt);
        mgr.applySpeedhackAudio();
    }
};

class $modify(UniversalGameLayer, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        auto& mgr = MacroManager::get();

        if (mgr.state == BotState::Playback) {
            while (mgr.playbackIndex < mgr.inputs.size() &&
                   mgr.inputs[mgr.playbackIndex].tick <= mgr.currentTick) {
                const auto& act = mgr.inputs[mgr.playbackIndex];
                mgr.isSimulatingInput = true;
                GJBaseGameLayer::handleButton(act.down, act.button, act.isPlayer1);
                mgr.isSimulatingInput = false;
                mgr.playbackIndex++;
            }
        }

        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        mgr.currentTick++;

        if (auto pl = typeinfo_cast<PlayLayer*>(this)) {
            updateTrajectoryPreview(pl);
        }
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        auto& mgr = MacroManager::get();

        if (mgr.state == BotState::Playback && mgr.blockPlaybackInputs && !mgr.isSimulatingInput) {
            return;
        }

        if (mgr.state == BotState::Record && !mgr.isSimulatingInput) {
            mgr.recordInput(button, down, isPlayer1);
        }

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
        g_trajectoryNode = nullptr;
        if (level) {
            if (mgr.autoLDM) level->m_lowDetailModeToggled = true;
            if (mgr.disableShake) level->m_disableShakeToggled = true;
        }
        g_checkpointTicks.clear();
        mgr.resetTick();
        return PlayLayer::init(level, dontCreateObjects);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (MacroManager::get().noclip) {
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        auto& mgr = MacroManager::get();
        mgr.releaseAllButtons();
        if (g_trajectoryNode) g_trajectoryNode->clear();
        PlayLayer::resetLevel();
        g_checkpointTicks.clear();
        mgr.resetTick();
    }

    void pauseGame(bool p0) {
        MacroManager::get().releaseAllButtons();
        PlayLayer::pauseGame(p0);
    }

    void onQuit() {
        auto& mgr = MacroManager::get();
        mgr.releaseAllButtons();
        g_trajectoryNode = nullptr;
        if (mgr.state == BotState::Playback || mgr.state == BotState::Record) {
            mgr.state = BotState::Off;
        }
        g_checkpointTicks.clear();
        mgr.resetTick();
        PlayLayer::onQuit();
    }

    void storeCheckpoint(CheckpointObject* cp) {
        PlayLayer::storeCheckpoint(cp);
        g_checkpointTicks.push_back(MacroManager::get().currentTick);
    }

    void loadFromCheckpoint(CheckpointObject* cp) {
        auto& mgr = MacroManager::get();
        mgr.releaseAllButtons();
        PlayLayer::loadFromCheckpoint(cp);
        if (!g_checkpointTicks.empty()) {
            uint64_t restoredTick = g_checkpointTicks.back();
            mgr.currentTick = restoredTick;
            mgr.trimAfterTick(restoredTick);
        }
    }

    void levelComplete() {
        auto& mgr = MacroManager::get();
        mgr.releaseAllButtons();
        if (mgr.safeMode && (mgr.state == BotState::Playback || mgr.state == BotState::Pathfinding || mgr.state == BotState::Record)) {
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
