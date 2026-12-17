#include "MacroManager.hpp"
#include <fmod.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <filesystem>

using namespace geode::prelude;

namespace {
    float sanitizePitchScale(float raw) {
        if (!std::isfinite(raw) || raw <= 0.05f) {
            return 1.0f;
        }
        return std::clamp(raw, 0.10f, 8.0f);
    }

    FMOD::System* resolveFMODSystem() {
        auto* audioEngine = FMODAudioEngine::sharedEngine();
        if (!audioEngine) {
            return nullptr;
        }
        return audioEngine->m_system;
    }

    std::filesystem::path resolveSaveDirectory() {
        auto* mod = Mod::get();
        if (mod) {
            std::string raw = mod->getSaveDir().string();
            if (!raw.empty()) {
                return std::filesystem::path(raw);
            }
        }
        return std::filesystem::current_path();
    }

    void scaleSystemChannels(FMOD::System* sys, float pitchScale) {
        if (!sys) {
            return;
        }

        int numChannels = 0;
        if (sys->getChannelsPlaying(&numChannels) != FMOD_OK || numChannels <= 0) {
            return;
        }

        int maxScan = std::min(numChannels + 32, 256);
        for (int i = 0; i < maxScan; ++i) {
            FMOD::Channel* ch = nullptr;
            if (sys->getChannel(i, &ch) == FMOD_OK && ch) {
                bool isPlaying = false;
                if (ch->isPlaying(&isPlaying) == FMOD_OK && isPlaying) {
                    FMOD::Sound* currentSound = nullptr;
                    if (ch->getCurrentSound(&currentSound) == FMOD_OK && currentSound) {
                        float baseFreq = 0.0f;
                        if (currentSound->getDefaults(&baseFreq, nullptr) == FMOD_OK && baseFreq > 0.0f) {
                            ch->setFrequency(baseFreq * pitchScale);
                        }
                    }
                }
            }
        }
    }

    void applyPitchToChannelGroup(FMOD::ChannelGroup* group, float pitchScale, int depth = 0) {
        if (!group || depth > 8) {
            return;
        }
        group->setPitch(pitchScale);

        int numSubGroups = 0;
        if (group->getNumGroups(&numSubGroups) == FMOD_OK && numSubGroups > 0) {
            for (int i = 0; i < numSubGroups; ++i) {
                FMOD::ChannelGroup* subGroup = nullptr;
                if (group->getGroup(i, &subGroup) == FMOD_OK && subGroup) {
                    applyPitchToChannelGroup(subGroup, pitchScale, depth + 1);
                }
            }
        }
    }
}

MacroManager& MacroManager::get() {
    static MacroManager instance;
    return instance;
}

void MacroManager::loadSettings() {
    auto* mod = Mod::get();
    if (!mod) return;

    auto savedSpeed = mod->getSavedValue<double>("speedhack", 1.0);
    speedhack = std::clamp(static_cast<float>(savedSpeed), 0.1f, 8.0f);

    auto savedTPS = mod->getSavedValue<double>("tps", 240.0);
    tps = std::clamp(static_cast<float>(savedTPS), 10.0f, 2000.0f);

    speedhackAudio = mod->getSavedValue<bool>("speedhack-audio", mod->getSettingValue<bool>("speedhack-audio"));
    noclip = mod->getSavedValue<bool>("noclip", mod->getSettingValue<bool>("default-noclip"));
    showTrajectory = mod->getSavedValue<bool>("show-trajectory", mod->getSettingValue<bool>("default-show-trajectory"));
    safeMode = mod->getSavedValue<bool>("safe-mode", mod->getSettingValue<bool>("default-safe-mode"));
    autoLDM = mod->getSavedValue<bool>("auto-ldm", mod->getSettingValue<bool>("default-auto-ldm"));
    disableShake = mod->getSavedValue<bool>("disable-shake", mod->getSettingValue<bool>("default-disable-shake"));
    blockPlaybackInputs = mod->getSavedValue<bool>("block-playback-inputs", true);
    macroAuthor = mod->getSavedValue<std::string>("macro-author", mod->getSettingValue<std::string>("default-author"));
    metadata.author = macroAuthor;

    std::string fmtStr = mod->getSavedValue<std::string>("export-format", "GDR2");
    exportFormat = (fmtStr == "GDR") ? MacroFormat::GDR : MacroFormat::GDR2;
}

void MacroManager::saveSettings() {
    auto* mod = Mod::get();
    if (!mod) return;

    mod->setSavedValue<double>("speedhack", static_cast<double>(speedhack));
    mod->setSavedValue<double>("tps", static_cast<double>(tps));
    mod->setSavedValue<bool>("speedhack-audio", speedhackAudio);
    mod->setSavedValue<bool>("noclip", noclip);
    mod->setSavedValue<bool>("show-trajectory", showTrajectory);
    mod->setSavedValue<bool>("safe-mode", safeMode);
    mod->setSavedValue<bool>("auto-ldm", autoLDM);
    mod->setSavedValue<bool>("disable-shake", disableShake);
    mod->setSavedValue<bool>("block-playback-inputs", blockPlaybackInputs);
    mod->setSavedValue<std::string>("macro-author", macroAuthor);
    mod->setSavedValue<std::string>("export-format", exportFormat == MacroFormat::GDR ? "GDR" : "GDR2");
}

void MacroManager::resetTick() {
    currentTick = 0;
    playbackIndex = 0;
}

void MacroManager::trimAfterTick(uint64_t tick) {
    inputs.erase(
        std::remove_if(inputs.begin(), inputs.end(), [tick](const RecordedAction& a) {
            return a.tick > tick;
        }),
        inputs.end()
    );
    playbackIndex = 0;
    while (playbackIndex < inputs.size() && inputs[playbackIndex].tick <= currentTick) {
        playbackIndex++;
    }
}

void MacroManager::recordInput(int button, bool down, bool isPlayer1) {
    inputs.push_back(RecordedAction{
        currentTick,
        button,
        down,
        isPlayer1
    });
}

void MacroManager::releaseAllButtons() {
    auto* gjbgl = GJBaseGameLayer::get();
    if (!gjbgl) return;

    isSimulatingInput = true;
    for (int btn : {1, 2, 3}) {
        gjbgl->handleButton(false, btn, true);
        gjbgl->handleButton(false, btn, false);
    }
    isSimulatingInput = false;
}

void MacroManager::startRecording() {
    releaseAllButtons();
    inputs.clear();
    resetTick();
    state = BotState::Record;
}

void MacroManager::startPlayback() {
    releaseAllButtons();
    resetTick();
    state = BotState::Playback;
}

void MacroManager::stopBot() {
    releaseAllButtons();
    state = BotState::Off;
}

void MacroManager::clearInputs() {
    inputs.clear();
    resetTick();
    if (state == BotState::Playback || state == BotState::Record) {
        state = BotState::Off;
    }
}

void MacroManager::setSpeedhack(float value) {
    speedhack = std::clamp(value, 0.1f, 8.0f);
    applySpeedhackAudio();
    saveSettings();
}

void MacroManager::setTPS(float value) {
    tps = std::clamp(value, 10.0f, 2000.0f);
    baseFPS = tps;
    metadata.framerate = tps;
    saveSettings();
}

void MacroManager::resetAudioPitch() {
    auto* sys = resolveFMODSystem();
    if (!sys) {
        return;
    }

    FMOD::ChannelGroup* masterGroup = nullptr;
    if (sys->getMasterChannelGroup(&masterGroup) == FMOD_OK && masterGroup) {
        applyPitchToChannelGroup(masterGroup, 1.0f);
    }
}

void MacroManager::applySpeedhackAudio() {
    auto* sys = resolveFMODSystem();
    if (!sys) {
        return;
    }

    float targetPitch = 1.0f;
    auto* pl = PlayLayer::get();
    bool inActiveGameplay = (pl && !pl->m_isPaused && !pl->m_player1->m_isDead);

    if (speedhackAudio && inActiveGameplay && !frameAdvance) {
        targetPitch = sanitizePitchScale(speedhack);
    }

    FMOD::ChannelGroup* masterGroup = nullptr;
    if (sys->getMasterChannelGroup(&masterGroup) == FMOD_OK && masterGroup) {
        applyPitchToChannelGroup(masterGroup, targetPitch);
    }

    if (std::abs(targetPitch - 1.0f) > 0.001f) {
        scaleSystemChannels(sys, targetPitch);
    }
}

void MacroManager::stepFrameAdvance(int frames) {
    frameAdvance = true;
    advanceFramesQueued += std::max(1, frames);
}

std::string MacroManager::sanitizeFilename(const std::string& raw) const {
    std::string out;
    out.reserve(raw.size());
    for (char c : raw) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') {
            out.push_back(c);
        } else if (c == ' ') {
            out.push_back('_');
        }
    }
    return out.empty() ? "UnnamedMacro" : out;
}

bool MacroManager::exportMacroGDR(const MacroMetadata& meta, bool isGdr2) {
    metadata = meta;
    if (!meta.name.empty()) {
        macroName = meta.name;
    }
    if (!meta.author.empty()) {
        macroAuthor = meta.author;
    }
    if (!meta.levelName.empty()) {
        levelName = meta.levelName;
    }
    if (meta.framerate >= 10.0f && meta.framerate <= 2000.0f) {
        tps = meta.framerate;
        baseFPS = meta.framerate;
    }

    MacroFormat fmt = isGdr2 ? MacroFormat::GDR2 : MacroFormat::GDR;
    exportFormat = fmt;
    std::string safe = sanitizeFilename(macroName);
    return !saveMacroToFile(safe, fmt).empty();
}

bool MacroManager::importMacroAuto(const std::string& nameOrLevel) {
    if (nameOrLevel.empty()) {
        return false;
    }
    std::string safe = sanitizeFilename(nameOrLevel);
    auto saveDir = resolveSaveDirectory();

    for (const std::string& ext : {".gdr2", ".gdr"}) {
        auto candidate = saveDir / (safe + ext);
        if (std::filesystem::exists(candidate)) {
            if (loadMacroFromFile(candidate.string())) {
                metadata.name = nameOrLevel;
                macroName = nameOrLevel;
                return true;
            }
        }
    }

    for (const auto& pathStr : listSavedMacros()) {
        std::filesystem::path p(pathStr);
        std::string stem = p.stem().string();
        std::string lowerStem = stem;
        std::string lowerQuery = safe;
        std::transform(lowerStem.begin(), lowerStem.end(), lowerStem.begin(), ::tolower);
        std::transform(lowerQuery.begin(), lowerQuery.end(), lowerQuery.begin(), ::tolower);
        if (lowerStem.find(lowerQuery) != std::string::npos) {
            if (loadMacroFromFile(pathStr)) {
                metadata.name = stem;
                macroName = stem;
                return true;
            }
        }
    }

    return false;
}

std::string MacroManager::serializeMacro(MacroFormat fmt) const {
    std::ostringstream out;
    const std::string& activeName = metadata.name.empty() ? macroName : metadata.name;
    const std::string& activeAuthor = metadata.author.empty() ? macroAuthor : metadata.author;
    const std::string& activeLevel = metadata.levelName.empty() ? levelName : metadata.levelName;
    float activeFps = metadata.framerate > 0.0f ? metadata.framerate : tps;

    if (fmt == MacroFormat::GDR2) {
        out << "{\n";
        out << "  \"format\": \"GDR2\",\n";
        out << "  \"version\": 2,\n";
        out << "  \"name\": \"" << activeName << "\",\n";
        out << "  \"author\": \"" << activeAuthor << "\",\n";
        out << "  \"description\": \"" << metadata.description << "\",\n";
        out << "  \"levelName\": \"" << activeLevel << "\",\n";
        out << "  \"levelId\": " << levelId << ",\n";
        out << "  \"fps\": " << activeFps << ",\n";
        out << "  \"inputs\": [\n";
        for (size_t i = 0; i < inputs.size(); ++i) {
            const auto& act = inputs[i];
            out << "    {\"tick\": " << act.tick
                << ", \"button\": " << act.button
                << ", \"down\": " << (act.down ? "true" : "false")
                << ", \"player1\": " << (act.isPlayer1 ? "true" : "false") << "}";
            if (i + 1 < inputs.size()) out << ",";
            out << "\n";
        }
        out << "  ]\n";
        out << "}\n";
    } else {
        out << "GDR1\n";
        out << "name=" << activeName << "\n";
        out << "author=" << activeAuthor << "\n";
        out << "description=" << metadata.description << "\n";
        out << "level=" << activeLevel << "\n";
        out << "level_id=" << levelId << "\n";
        out << "tps=" << activeFps << "\n";
        out << "count=" << inputs.size() << "\n";
        for (const auto& act : inputs) {
            out << act.tick << " " << act.button << " " << (act.down ? 1 : 0) << " " << (act.isPlayer1 ? 1 : 0) << "\n";
        }
    }
    return out.str();
}

bool MacroManager::deserializeMacro(const std::string& content, MacroFormat* outFormat) {
    std::vector<RecordedAction> parsed;
    MacroFormat detected = MacroFormat::GDR;

    if (content.find("\"format\": \"GDR2\"") != std::string::npos || content.find("\"inputs\"") != std::string::npos) {
        detected = MacroFormat::GDR2;
        size_t pos = 0;
        while ((pos = content.find("\"tick\"", pos)) != std::string::npos) {
            RecordedAction act{0, 1, true, true};
            size_t colonTick = content.find(':', pos);
            if (colonTick != std::string::npos) {
                act.tick = std::strtoull(content.c_str() + colonTick + 1, nullptr, 10);
            }
            size_t btnPos = content.find("\"button\"", pos);
            if (btnPos != std::string::npos && btnPos < pos + 140) {
                size_t c = content.find(':', btnPos);
                if (c != std::string::npos) act.button = std::atoi(content.c_str() + c + 1);
            }
            size_t downPos = content.find("\"down\"", pos);
            if (downPos != std::string::npos && downPos < pos + 140) {
                size_t c = content.find(':', downPos);
                if (c != std::string::npos) {
                    std::string sub = content.substr(c + 1, 10);
                    act.down = (sub.find("true") != std::string::npos);
                }
            }
            size_t p1Pos = content.find("\"player1\"", pos);
            if (p1Pos != std::string::npos && p1Pos < pos + 140) {
                size_t c = content.find(':', p1Pos);
                if (c != std::string::npos) {
                    std::string sub = content.substr(c + 1, 10);
                    act.isPlayer1 = (sub.find("true") != std::string::npos);
                }
            }
            parsed.push_back(act);
            pos = colonTick != std::string::npos ? colonTick + 1 : pos + 6;
        }
    } else {
        detected = MacroFormat::GDR;
        std::istringstream iss(content);
        std::string line;
        while (std::getline(iss, line)) {
            if (line.empty() || line.rfind("GDR1", 0) == 0 || line.rfind("name=", 0) == 0 ||
                line.rfind("author=", 0) == 0 || line.rfind("description=", 0) == 0 ||
                line.rfind("level=", 0) == 0 || line.rfind("level_id=", 0) == 0 ||
                line.rfind("tps=", 0) == 0 || line.rfind("count=", 0) == 0) {
                if (line.rfind("tps=", 0) == 0) {
                    float val = std::strtof(line.c_str() + 4, nullptr);
                    if (val >= 10.0f && val <= 2000.0f) {
                        tps = val;
                        metadata.framerate = val;
                    }
                } else if (line.rfind("name=", 0) == 0) {
                    metadata.name = line.substr(5);
                    macroName = metadata.name;
                } else if (line.rfind("author=", 0) == 0) {
                    metadata.author = line.substr(7);
                    macroAuthor = metadata.author;
                } else if (line.rfind("description=", 0) == 0) {
                    metadata.description = line.substr(12);
                }
                continue;
            }
            std::istringstream lss(line);
            uint64_t t = 0;
            int b = 1, d = 0, p1 = 1;
            if (lss >> t >> b >> d >> p1) {
                parsed.push_back(RecordedAction{t, b, d != 0, p1 != 0});
            }
        }
    }

    if (parsed.empty() && content.find("\"inputs\": []") == std::string::npos && content.find("count=0") == std::string::npos) {
        return false;
    }

    inputs = std::move(parsed);
    resetTick();
    if (outFormat) *outFormat = detected;
    return true;
}

std::string MacroManager::saveMacroToFile(const std::string& filename, MacroFormat fmt) {
    auto saveDir = resolveSaveDirectory();
    std::filesystem::create_directories(saveDir);

    std::string cleanName = sanitizeFilename(filename.empty() ? macroName : filename);
    std::string ext = (fmt == MacroFormat::GDR2) ? ".gdr2" : ".gdr";
    if (cleanName.size() < ext.size() || cleanName.substr(cleanName.size() - ext.size()) != ext) {
        cleanName += ext;
    }

    auto fullPath = saveDir / cleanName;
    std::ofstream ofs(fullPath, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        return "";
    }
    std::string data = serializeMacro(fmt);
    ofs.write(data.data(), static_cast<std::streamsize>(data.size()));
    ofs.close();
    return fullPath.string();
}

bool MacroManager::loadMacroFromFile(const std::string& filepath, std::string* outError) {
    std::ifstream ifs(filepath, std::ios::binary);
    if (!ifs.is_open()) {
        if (outError) *outError = "Could not open macro file.";
        return false;
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    MacroFormat fmt = MacroFormat::GDR2;
    if (!deserializeMacro(oss.str(), &fmt)) {
        if (outError) *outError = "Invalid or corrupted macro file.";
        return false;
    }
    exportFormat = fmt;
    return true;
}

std::vector<std::string> MacroManager::listSavedMacros() const {
    std::vector<std::string> results;
    auto saveDir = resolveSaveDirectory();
    if (!std::filesystem::exists(saveDir)) {
        return results;
    }
    for (const auto& entry : std::filesystem::directory_iterator(saveDir)) {
        if (!entry.is_regular_file()) continue;
        auto ext = entry.path().extension().string();
        if (ext == ".gdr" || ext == ".gdr2") {
            results.push_back(entry.path().string());
        }
    }
    std::sort(results.begin(), results.end());
    return results;
}
