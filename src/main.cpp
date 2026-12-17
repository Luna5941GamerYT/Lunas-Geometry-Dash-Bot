#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <vector>
#include <cmath>
#include "MacroManager.hpp"
#include "BotUI.hpp"

using namespace geode::prelude;

static std::vector<uint64_t> g_checkpointTicks;
static CCDrawNode* g_trajectoryNode = nullptr;

$execute {
    MacroManager::get().loadSettings();
}

static void clearTrajectoryNode() {
    if (g_trajectoryNode) {
        g_trajectoryNode->clear();
        g_trajectoryNode->removeFromParent();
        g_trajectoryNode = nullptr;
    }
}

static void updateTrajectoryPreview(PlayLayer* pl) {
    auto& mgr = MacroManager::get();
    if (!pl || !pl->m_player1 || pl->m_isPaused || pl->m_player1->m_isDead) {
        if (g_trajectoryNode) g_trajectoryNode->clear();
        return;
    }

    if (!mgr.showTrajectory) {
        if (g_trajectoryNode) g_trajectoryNode->clear();
        return;
    }

    auto* parentLayer = pl->m_objectLayer ? static_cast<CCNode*>(pl->m_objectLayer) : static_cast<CCNode*>(pl);
    if (!g_trajectoryNode || g_trajectoryNode->getParent() != parentLayer) {
        clearTrajectoryNode();
        g_trajectoryNode = CCDrawNode::create();
        g_trajectoryNode->setID("universalbot-trajectory"_spr);
        parentLayer->addChild(g_trajectoryNode, 999);
    }

    g_trajectoryNode->clear();

    auto* p1 = pl->m_player1;
    CCPoint pos = p1->getPosition();
    double yVel = p1->m_yVelocity;
    float gravity = p1->m_isUpsideDown ? -1.0f : 1.0f;

    float speedMult = 1.0f;
    if (p1->m_playerSpeed == 0.7f) speedMult = 0.7f;
    else if (p1->m_playerSpeed == 0.9f) speedMult = 0.9f;
    else if (p1->m_playerSpeed == 1.1f) speedMult = 1.1f;
    else if (p1->m_playerSpeed == 1.3f) speedMult = 1.3f;
    else if (p1->m_playerSpeed == 1.6f) speedMult = 1.6f;
    else if (p1->m_playerSpeed > 0.1f) speedMult = p1->m_playerSpeed;

    float velX = 311.58f * speedMult;
    float floorY = pl->m_groundLayer ? (pl->m_groundLayer->getPositionY() + 90.0f) : 105.0f;
    float stepDt = 1.0f / std::max(60.0f, mgr.tps);
    float simGravity = 2350.0f * gravity;

    float simX = pos.x;
    float simY = pos.y;
    float simVy = static_cast<float>(yVel);

    for (int i = 1; i <= 36; ++i) {
        float dt = stepDt * 3.0f;
        simX += velX * dt;
        simVy -= simGravity * dt;
        simY += simVy * dt;

        if (gravity > 0.0f && simY <= floorY) {
            simY = floorY;
            simVy = 0.0f;
        }

        float alpha = std::max(0.15f, 0.90f - static_cast<float>(i) * 0.02f);
        g_trajectoryNode->drawDot({ simX, simY }, 2.6f, { 0.15f, 0.95f, 1.0f, alpha });
    }
}

class $modify(UniversalScheduler, CCScheduler) {
    void update(float dt) {
        auto& mgr = MacroManager::get();
        auto* pl = PlayLayer::get();
        bool activeGameplay = (pl && !pl->m_isPaused && !pl->m_player1->m_isDead);

        if (activeGameplay) {
            if (mgr.frameAdvance) {
                if (mgr.advanceFramesQueued <= 0) {
                    mgr.resetAudioPitch();
                    return;
                }
                mgr.advanceFramesQueued--;
                dt = 1.0f / std::max(10.0f, mgr.tps);
                mgr.resetAudioPitch();
            } else if (mgr.speedhack != 1.0f && mgr.speedhack > 0.01f) {
                dt *= mgr.speedhack;
                mgr.applySpeedhackAudio();
            } else {
                mgr.resetAudioPitch();
            }
        } else {
            mgr.resetAudioPitch();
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
        MacroManager::get().resetAudioPitch();
        if (g_trajectoryNode) g_trajectoryNode->clear();
        PlayLayer::pauseGame(p0);
    }

    void onQuit() {
        auto& mgr = MacroManager::get();
        mgr.releaseAllButtons();
        mgr.resetAudioPitch();
        clearTrajectoryNode();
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
        mgr.resetAudioPitch();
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
