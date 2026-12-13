#pragma once
#include "MacroManager.hpp"
#include <Geode/utils/web.hpp>
#include <matjson.hpp>
#include <fstream>

using namespace geode::prelude;

MacroManager& MacroManager::get() {
    static MacroManager instance;
    return instance;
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
    std::filesystem::create_directories(dir);
    return dir;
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

    auto filePath = getMacroFolder() / (levelName + ".ubot.json");
    std::ofstream out(filePath);
    if (!out.is_open()) return false;
    out << root.dump();
    out.close();

    log::info("Exported macro to {}", filePath.string());
    return true;
}

bool MacroManager::importMacro(const std::string& fileName) {
    auto filePath = getMacroFolder() / fileName;
    std::ifstream in(filePath);
    if (!in.is_open()) return false;

    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto parsed = matjson::parse(content);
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
    auto req = web::WebRequest();
    req.get(url).listen([this, saveName](web::WebResponse* res) {
        if (res->ok()) {
            auto text = res->string().unwrapOr("");
            auto filePath = getMacroFolder() / (saveName + ".ubot.json");
            std::ofstream out(filePath);
            out << text;
            out.close();
            FLAlertLayer::create("UniversalBot", "Macro downloaded directly to device!", "OK")->show();
        } else {
            FLAlertLayer::create("Download Failed", "Could not fetch macro from server.", "OK")->show();
        }
    });
}
