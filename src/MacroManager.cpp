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
    int button;      // 1 = Jump/Action, 2 = Left, 3 = Right
    bool down;       // true = push, false = release
    bool isPlayer1;  // supports Dual gameplay (P1 & P2)
};

class MacroManager {
public:
    static MacroManager& get();

    BotState state = BotState::Off;
    uint64_t currentTick = 0;
    size_t playbackIndex = 0;
    std::vector<MacroInput> inputs;

    // Recording & Playback
    void resetTick();
    void recordInput(int button, bool down, bool isPlayer1);
    void trimAfterTick(uint64_t tick);

    // Cross-Version Export & Import (Saves directly to phone storage)
    bool exportMacro(const std::string& levelName);
    bool importMacro(const std::string& fileName);
    std::filesystem::path getMacroFolder();

    // In-App Macro Hub Downloader (No browser needed)
    void downloadMacroFromURL(const std::string& url, const std::string& saveName);
};

