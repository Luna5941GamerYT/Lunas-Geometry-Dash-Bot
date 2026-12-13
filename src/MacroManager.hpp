#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <string>

enum class BotState {
    Off,
    Record,
    Playback,
    Pathfinding
};

struct MacroInput {
    uint64_t tick;
    int button;
    bool down;
    bool isPlayer1;
};

class MacroManager {
public:
    static MacroManager& get();

    BotState state = BotState::Off;
    uint64_t currentTick = 0;
    size_t playbackIndex = 0;
    std::vector<MacroInput> inputs;

    // Bot & Gameplay Toggles
    bool safeMode = true;
    bool frameAdvance = false;
    int advanceFramesQueued = 0;
    float speedhack = 1.0f;

    // Visual & Performance Toggles (LDM + No Shake)
    bool autoLDM = false;
    bool disableShake = false;

    void loadSettings();
    void saveSettings();

    void resetTick();
    void recordInput(int button, bool down, bool isPlayer1);
    void trimAfterTick(uint64_t tick);

    bool exportMacro(const std::string& levelName);
    bool importMacro(const std::string& fileName);
    std::filesystem::path getMacroFolder();

    void downloadMacroFromURL(const std::string& url, const std::string& saveName);
};
