#include "MacroManager.hpp"
#include <Geode/utils/web.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/async.hpp>
#include <fmod.hpp>
#include <matjson.hpp>
#include <fstream>
#include <algorithm>
#include <cstring>

using namespace geode::prelude;

MacroManager& MacroManager::get() {
    static MacroManager instance;
    return instance;
}

void MacroManager::loadSettings() {
    auto mod = Mod::get();
    safeMode = mod->getSettingValue<bool>("default-safe-mode");
    autoLDM = mod->getSettingValue<bool>("auto-ldm");
    disableShake = mod->getSettingValue<bool>("disable-shake");
    blockPlaybackInputs = mod->getSettingValue<bool>("block-playback-inputs");
    noclip = mod->getSettingValue<bool>("default-noclip");
    showTrajectory = mod->getSettingValue<bool>("default-show-trajectory");
    speedhackAudio = mod->getSettingValue<bool>("speedhack-audio");
}

void MacroManager::saveSettings() {
    auto mod = Mod::get();
    mod->setSettingValue<bool>("default-safe-mode", safeMode);
    mod->setSettingValue<bool>("auto-ldm", autoLDM);
    mod->setSettingValue<bool>("disable-shake", disableShake);
    mod->setSettingValue<bool>("block-playback-inputs", blockPlaybackInputs);
    mod->setSettingValue<bool>("default-noclip", noclip);
    mod->setSettingValue<bool>("default-show-trajectory", showTrajectory);
    mod->setSettingValue<bool>("speedhack-audio", speedhackAudio);
}

void MacroManager::setTPS(float newTPS) {
    if (newTPS < 10.0f) newTPS = 10.0f;
    if (newTPS > 2000.0f) newTPS = 2000.0f;
    tps = newTPS;
    metadata.framerate = tps;
}

void MacroManager::setSpeedhack(float newSpeed) {
    if (newSpeed < 0.05f) newSpeed = 0.05f;
    if (newSpeed > 10.0f) newSpeed = 10.0f;
    speedhack = newSpeed;
    applySpeedhackAudio();
}

void MacroManager::applySpeedhackAudio() {
    if (!speedhackAudio) return;

    auto engine = FMODAudioEngine::sharedEngine();
    if (!engine) return;

    auto* system = engine->m_system;
    if (!system) return;

    int channels = 0;
    system->getChannelsPlaying(&channels, nullptr);
    for (int i = 0; i < channels; ++i) {
        FMOD::Channel* ch = nullptr;
        if (system->getChannel(i, &ch) == FMOD_OK && ch) {
            bool playing = false;
            if (ch->isPlaying(&playing) == FMOD_OK && playing) {
                ch->setPitch(speedhack);
            }
        }
    }
}

void MacroManager::resetTick() {
    currentTick = 0;
    playbackIndex = 0;
    releaseAllButtons();
}

void MacroManager::releaseAllButtons() {
    auto pl = PlayLayer::get();
    if (!pl) return;

    isSimulatingInput = true;
    for (int btn = 1; btn <= 3; ++btn) {
        pl->handleButton(false, btn, true);
        pl->handleButton(false, btn, false);
    }
    isSimulatingInput = false;
}

void MacroManager::recordInput(int button, bool down, bool isPlayer1) {
    if (state != BotState::Record || isSimulatingInput) return;

    if (!inputs.empty()) {
        const auto& last = inputs.back();
        if (last.tick == currentTick && last.button == button &&
            last.down == down && last.isPlayer1 == isPlayer1) {
            return;
        }
    }
    inputs.push_back({ currentTick, button, down, isPlayer1 });
}

void MacroManager::trimAfterTick(uint64_t tick) {
    while (!inputs.empty() && inputs.back().tick >= tick) {
        inputs.pop_back();
    }
}

std::string MacroManager::sanitizeFilename(const std::string& rawName) {
    std::string cleaned = rawName;
    const std::string invalidChars = "\\/:*?\"<>|";
    cleaned.erase(
        std::remove_if(cleaned.begin(), cleaned.end(), [&](char c) {
            return invalidChars.find(c) != std::string::npos;
        }),
        cleaned.end()
    );
    size_t start = cleaned.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "macro";
    size_t end = cleaned.find_last_not_of(" \t\r\n");
    cleaned = cleaned.substr(start, end - start + 1);
    return cleaned.empty() ? "macro" : cleaned;
}

std::string MacroManager::getMacroFolderStr() {
    auto dir = Mod::get()->getSaveDir() / "macros";
    (void)file::createDirectoryAll(dir);
    return dir.string();
}

bool MacroManager::exportMacroGDR(const MacroMetadata& meta, bool isGdr2) {
    metadata = meta;
    std::string safeName = sanitizeFilename(meta.name);
    std::string ext = isGdr2 ? ".gdr2" : ".gdr";

    std::string folderStr = getMacroFolderStr();
    std::string filePathStr = folderStr + "/" + safeName + ext;

    float fps = meta.framerate > 0.f ? meta.framerate : tps;

    if (isGdr2) {
        std::ofstream out(filePathStr, std::ios::binary);
        if (!out.is_open()) return false;

        const char magic[4] = { 'G', 'D', 'R', '2' };
        uint32_t version = 2;
        out.write(magic, 4);
        out.write(reinterpret_cast<const char*>(&version), sizeof(version));

        auto writeStr = [&](const std::string& s) {
            uint32_t len = static_cast<uint32_t>(s.size());
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            if (len > 0) out.write(s.data(), len);
        };

        writeStr(meta.name.empty() ? safeName : meta.name);
        writeStr(meta.author);
        writeStr(meta.description);

        out.write(reinterpret_cast<const char*>(&fps), sizeof(fps));

        uint64_t count = static_cast<uint64_t>(inputs.size());
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));

        for (const auto& act : inputs) {
            out.write(reinterpret_cast<const char*>(&act.tick), sizeof(act.tick));
            uint8_t flags = static_cast<uint8_t>(act.button & 0x0F)
                          | (act.down ? 0x10 : 0x00)
                          | (act.isPlayer1 ? 0x20 : 0x00);
            out.write(reinterpret_cast<const char*>(&flags), sizeof(flags));
        }

        out.close();
        log::info("Exported GDR2 macro to {}", filePathStr);
        return true;
    } else {
        matjson::Value root = matjson::Value::object();
        root["format"] = "GDR";
        root["version"] = 1;
        root["name"] = meta.name.empty() ? safeName : meta.name;
        root["author"] = meta.author;
        root["description"] = meta.description;
        root["framerate"] = fps;

        std::vector<matjson::Value> items;
        items.reserve(inputs.size());
        for (const auto& act : inputs) {
            matjson::Value item = matjson::Value::object();
            item["frame"] = act.tick;
            item["btn"] = act.button;
            item["down"] = act.down;
            item["2p"] = !act.isPlayer1;
            items.push_back(item);
        }
        root["inputs"] = matjson::Value(items);

        auto res = file::writeString(filePathStr, root.dump());
        if (!res) return false;

        log::info("Exported GDR macro to {}", filePathStr);
        return true;
    }
}

bool MacroManager::importMacroAuto(const std::string& baseName) {
    std::string safeName = sanitizeFilename(baseName);
    std::string folderStr = getMacroFolderStr();

    std::vector<std::string> candidates = {
        folderStr + "/" + safeName + ".gdr2",
        folderStr + "/" + safeName + ".gdr",
        folderStr + "/" + safeName + ".ubot.json",
        folderStr + "/" + baseName
    };

    for (const auto& pathStr : candidates) {
        if (std::ifstream(pathStr).good()) {
            if (importMacroFile(pathStr)) return true;
        }
    }
    return false;
}

bool MacroManager::importMacroFile(const std::string& filePathStr) {
    auto hasSuffix = [](const std::string& str, const std::string& suffix) {
        return str.size() >= suffix.size() &&
               str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
    };

    if (hasSuffix(filePathStr, ".gdr2")) {
        std::ifstream in(filePathStr, std::ios::binary);
        if (!in.is_open()) return false;

        char magic[4] = {};
        in.read(magic, 4);
        if (std::memcmp(magic, "GDR2", 4) != 0) return false;

        uint32_t version = 0;
        in.read(reinterpret_cast<char*>(&version), sizeof(version));

        auto readStr = [&]() -> std::string {
            uint32_t len = 0;
            in.read(reinterpret_cast<char*>(&len), sizeof(len));
            if (len > 1024 * 1024) return "";
            std::string s(len, '\0');
            if (len > 0) in.read(&s[0], len);
            return s;
        };

        MacroMetadata loadedMeta;
        loadedMeta.name = readStr();
        loadedMeta.author = readStr();
        loadedMeta.description = readStr();
        in.read(reinterpret_cast<char*>(&loadedMeta.framerate), sizeof(loadedMeta.framerate));

        uint64_t count = 0;
        in.read(reinterpret_cast<char*>(&count), sizeof(count));

        std::vector<MacroInput> loadedInputs;
        loadedInputs.reserve(static_cast<size_t>(std::min<uint64_t>(count, 500000)));

        for (uint64_t i = 0; i < count && in.good(); ++i) {
            uint64_t tick = 0;
            uint8_t flags = 0;
            in.read(reinterpret_cast<char*>(&tick), sizeof(tick));
            in.read(reinterpret_cast<char*>(&flags), sizeof(flags));
            int btn = static_cast<int>(flags & 0x0F);
            bool down = (flags & 0x10) != 0;
            bool p1 = (flags & 0x20) != 0;
            loadedInputs.push_back({ tick, btn, down, p1 });
        }

        metadata = loadedMeta;
        if (metadata.framerate > 0.f) tps = metadata.framerate;
        inputs = std::move(loadedInputs);
        resetTick();
        return true;
    }

    auto contentRes = file::readString(filePathStr);
    if (!contentRes) return false;

    auto parsed = matjson::parse(contentRes.unwrap());
    if (!parsed) return false;

    auto root = parsed.unwrap();
    if (!root.contains("inputs")) return false;

    std::string fallbackStem = filePathStr;
    auto slashPos = fallbackStem.find_last_of("/\\");
    if (slashPos != std::string::npos) fallbackStem = fallbackStem.substr(slashPos + 1);
    auto dotPos = fallbackStem.find('.');
    if (dotPos != std::string::npos) fallbackStem = fallbackStem.substr(0, dotPos);

    MacroMetadata loadedMeta;
    loadedMeta.name = root["name"].asString().unwrapOr(fallbackStem);
    loadedMeta.author = root["author"].asString().unwrapOr("");
    loadedMeta.description = root["description"].asString().unwrapOr("");
    loadedMeta.framerate = static_cast<float>(root["framerate"].asDouble().unwrapOr(240.0));

    std::vector<MacroInput> loadedInputs;
    for (const auto& item : root["inputs"]) {
        MacroInput act;
        if (item.contains("frame")) {
            act.tick = item["frame"].asUInt().unwrapOr(0);
            act.button = item["btn"].asInt().unwrapOr(1);
            act.down = item["down"].asBool().unwrapOr(false);
            act.isPlayer1 = !item["2p"].asBool().unwrapOr(false);
        } else {
            act.tick = item["t"].asUInt().unwrapOr(0);
            act.button = item["b"].asInt().unwrapOr(1);
            act.down = item["d"].asBool().unwrapOr(false);
            act.isPlayer1 = item["p1"].asBool().unwrapOr(true);
        }
        loadedInputs.push_back(act);
    }

    metadata = loadedMeta;
    if (metadata.framerate > 0.f) tps = metadata.framerate;
    inputs = std::move(loadedInputs);
    resetTick();
    return true;
}

void MacroManager::downloadMacroFromURL(const std::string& url, const std::string& saveName) {
    async::spawn(
        web::WebRequest().get(url),
        [saveName](web::WebResponse res) {
            if (res.ok()) {
                auto text = res.string().unwrapOr("");
                std::string folderStr = MacroManager::get().getMacroFolderStr();
                std::string safeName = MacroManager::get().sanitizeFilename(saveName);
                (void)file::writeString(folderStr + "/" + safeName + ".gdr", text);
                FLAlertLayer::create("UniversalBot", "Macro downloaded directly to device!", "OK")->show();
            } else {
                FLAlertLayer::create("Download Failed", "Could not fetch macro from server.", "OK")->show();
            }
        }
    );
}
