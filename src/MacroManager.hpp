#pragma once

#include <Geode/Geode.hpp>
#include <vector>
#include <string>
#include <cstdint>

using namespace geode::prelude;

enum class BotState {
    Off,
    Record,
    Playback,
    Pathfinding
};

enum class MacroFormat {
    GDR,
    GDR2
};

struct RecordedAction {
    uint64_t tick;
    int button;
    bool down;
    bool isPlayer1;
};

struct MacroMetadata {
    std::string name = "UnnamedMacro";
    std::string author = "Luna5941GamerYT";
    std::string description;
    std::string levelName = "Level";
    int levelId = 0;
    float framerate = 240.0f;
};

class MacroManager {
public:
    static MacroManager& get();

    BotState state = BotState::Off;
    MacroFormat exportFormat = MacroFormat::GDR2;

    std::vector<RecordedAction> inputs;
    uint64_t currentTick = 0;
    size_t playbackIndex = 0;
    bool isSimulatingInput = false;

    // Speedhack, TPS & Audio controls
    float speedhack = 1.0f;
    float tps = 240.0f;
    bool speedhackAudio = true;

    // Gameplay / Visual / Safety options
    bool autoLDM = false;
    bool disableShake = false;
    bool safeMode = true;
    bool frameAdvance = false;
    int advanceFramesQueued = 0;
    bool noclip = false;
    bool showTrajectory = false;
    bool blockPlaybackInputs = false;

    // Macro export metadata
    MacroMetadata metadata;
    std::string macroName = "UnnamedMacro";
    std::string macroAuthor = "Luna5941GamerYT";
    std::string levelName = "Level";
    int levelId = 0;
    float baseFPS = 240.0f;

    void loadSettings();
    void saveSettings();

    void resetTick();
    void trimAfterTick(uint64_t tick);
    void recordInput(int button, bool down, bool isPlayer1);
    void releaseAllButtons();

    void startRecording();
    void startPlayback();
    void stopBot();
    void clearInputs();

    void setSpeedhack(float value);
    void setTPS(float value);
    void applySpeedhackAudio();
    void resetAudioPitch();
    void stepFrameAdvance(int frames = 1);

    std::string sanitizeFilename(const std::string& raw) const;
    bool exportMacroGDR(const MacroMetadata& meta, bool isGdr2);
    bool importMacroAuto(const std::string& nameOrLevel);

    std::string serializeMacro(MacroFormat fmt) const;
    bool deserializeMacro(const std::string& content, MacroFormat* outFormat = nullptr);

    std::string saveMacroToFile(const std::string& filename, MacroFormat fmt);
    bool loadMacroFromFile(const std::string& filepath, std::string* outError = nullptr);
    std::vector<std::string> listSavedMacros() const;
};
