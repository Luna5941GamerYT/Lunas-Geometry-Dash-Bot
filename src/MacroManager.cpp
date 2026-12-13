#include "MacroManager.hpp"
#include <Geode/utils/web.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/async.hpp>
#include <matjson.hpp>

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
}

void MacroManager::saveSettings() {
    auto mod = Mod::get();
    mod->setSettingValue<bool>("default-safe-mode", safeMode);
    mod->setSettingValue<bool>("auto-ldm", autoLDM);
    mod->setSettingValue<bool>("disable-shake", disableShake);
}

void MacroManager::resetTick() {
    currentTick = 0;
    playbackIndex = 0;
}

void MacroManager::recordInput(int button, bool down, bool isPlayer1) {
    if (state != BotState::Record) return;
    inputs.push_back({ currentTick, button, down, isPlayer1 });
}

void MacroManager::trimAfterTick(uint64_t tick) {
    while (!inputs.empty() && inputs.back().tick > tick) {
        inputs.pop_back();
    }
}

std::filesystem::path MacroManager::getMacroFolder() {
    auto dir = Mod::get()->getSaveDir() / "macros";
    (void)file::createDirectoryAll(dir);
    return dir.native();
}

bool MacroManager::exportMacro(const std::string& levelName) {
    matjson::Value root = matjson::Value::object();
    root["format"] = "UniversalBot-v1";
    root["tps"] = 240;
    root["level"] = levelName;

    matjson::Value arr = matjson::Value::array();
    for (const auto& act : inputs) {
        matjson::Value item = matjson::Value::object();
        item["t"] = act.tick;
        item["b"] = act.button;
        item["d"] = act.down;
        item["p1"] = act.isPlayer1;
        arr.push(item);
    }
    root["inputs"] = arr;

    auto folder = Mod::get()->getSaveDir() / "macros";
    (void)file::createDirectoryAll(folder);
    auto filePath = folder / (levelName + ".ubot.json");
    auto res = file::writeString(filePath, root.dump());
    if (!res) return false;

    log::info("Exported macro to {}", filePath);
    return true;
}

bool MacroManager::importMacro(const std::string& fileName) {
    auto filePath = Mod::get()->getSaveDir() / "macros" / fileName;
    auto contentRes = file::readString(filePath);
    if (!contentRes) return false;

    auto parsed = matjson::parse(contentRes.unwrap());
    if (!parsed) return false;

    auto root = parsed.unwrap();
    if (!root.contains("inputs")) return false;

    inputs.clear();
    for (const auto& item : root["inputs"]) {
        MacroInput act;
        act.tick = item["t"].asUInt().unwrapOr(0);
        act.button = item["b"].asInt().unwrapOr(1);
        act.down = item["d"].asBool().unwrapOr(false);
        act.isPlayer1 = item["p1"].asBool().unwrapOr(true);
        inputs.push_back(act);
    }
    resetTick();
    return true;
}

void MacroManager::downloadMacroFromURL(const std::string& url, const std::string& saveName) {
    async::spawn(
        web::WebRequest().get(url),
        [saveName](web::WebResponse res) {
            if (res.ok()) {
                auto text = res.string().unwrapOr("");
                auto folder = Mod::get()->getSaveDir() / "macros";
                (void)file::createDirectoryAll(folder);
                (void)file::writeString(folder / (saveName + ".ubot.json"), text);
                FLAlertLayer::create("UniversalBot", "Macro downloaded directly to device!", "OK")->show();
            } else {
                FLAlertLayer::create("Download Failed", "Could not fetch macro from server.", "OK")->show();
            }
        }
    );
}
