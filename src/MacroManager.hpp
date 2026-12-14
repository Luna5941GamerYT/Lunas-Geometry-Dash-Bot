#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <string>
#include <filesystem>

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

struct MacroMetadata {
    std::string name;
    std::string author;
    std::string description;
    float framerate = 240.0f;
};

class MacroManager {
public:
    static MacroManager& get();

    BotState state = BotState::Off;
    uint64_t currentTick = 0;
    size_t playbackIndex = 0;
    std::vector<MacroInput> inputs;
    MacroMetadata metadata;

    // Internal flag to separate bot-injected inputs from real human inputs
    bool isSimulatingInput = false;

    // Bot & Gameplay Toggles
    bool safeMode = true;
    bool blockPlaybackInputs = true;
    bool frameAdvance = false;
    int advanceFramesQueued = 0;
    float speedhack = 1.0f;

    // Visual & Performance Toggles (LDM + No Shake)
    bool autoLDM = false;
    bool disableShake = false;

    void loadSettings();
    void saveSettings();

    void resetTick();
    void releaseAllButtons();
    void recordInput(int button, bool down, bool isPlayer1);
    void trimAfterTick(uint64_t tick);

    std::string sanitizeFilename(const std::string& rawName);
    bool exportMacroGDR(const MacroMetadata& meta, bool isGdr2);
    bool importMacroAuto(const std::string& baseName);
    bool importMacroFile(const std::filesystem::path& filePath);
    std::filesystem::path getMacroFolder();

    void downloadMacroFromURL(const std::string& url, const std::string& saveName);
};
