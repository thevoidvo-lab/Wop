#include "mod/PrivateHomeMod.h"

#include <pl/Mod.hpp>
#include <pl/Config.hpp>
#include <pl/Logger.hpp>
#include <pl/Hook.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <memory>
#include <mutex>

namespace privatehome {

PrivateHomeMod& PrivateHomeMod::instance() {
    static PrivateHomeMod instance;
    return instance;
}

PrivateHomeMod::PrivateHomeMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool PrivateHomeMod::load() {
    auto& self = getSelf();
    self.getLogger().debug("Loading PrivateHome...");

    // Create data directories
    std::error_code ec;
    mDataDir = self.getDataDir();
    mPlayersDir = mDataDir / "players";

    std::filesystem::create_directories(mDataDir, ec);
    if (ec) {
        self.getLogger().error("Failed to create data directory {}: {}", mDataDir.string(), ec.message());
        return false;
    }

    std::filesystem::create_directories(mPlayersDir, ec);
    if (ec) {
        self.getLogger().error("Failed to create players directory {}: {}", mPlayersDir.string(), ec.message());
        return false;
    }

    // Load typed config
    mConfigFile.reset(new pl::config::ConfigFile<ModConfig>());
    if (!mConfigFile->load()) {
        self.getLogger().warn("Failed to load typed config, using defaults");
    }
    mConfig = mConfigFile->value();

    self.getLogger().info("Loaded PrivateHome v{} from {}", self.getVersion(), self.getModDir().string());
    return true;
}

bool PrivateHomeMod::enable() {
    auto& self = getSelf();
    self.getLogger().debug("Enabling PrivateHome...");

    if (!mConfig.enabled) {
        self.getLogger().info("PrivateHome is disabled by config");
        return true;
    }

    self.getLogger().info("PrivateHome enabled");
    return true;
}

bool PrivateHomeMod::disable() {
    auto& self = getSelf();
    self.getLogger().debug("Disabling PrivateHome...");

    // Save all player data before disabling
    std::lock_guard<std::mutex> lock(mDataMutex);
    for (auto& [xuid, data] : mPlayerData) {
        savePlayerData(xuid);
    }

    self.getLogger().info("PrivateHome disabled");
    return true;
}

bool PrivateHomeMod::unload() {
    auto& self = getSelf();
    self.getLogger().debug("Unloading PrivateHome...");

    // Save all player data
    std::lock_guard<std::mutex> lock(mDataMutex);
    for (auto& [xuid, data] : mPlayerData) {
        savePlayerData(xuid);
    }
    mPlayerData.clear();

    mConfigFile.reset();
    self.getLogger().info("PrivateHome unloaded");
    return true;
}

bool PrivateHomeMod::onCommand(std::string_view playerXuid, std::string_view playerName,
                               std::string_view command, std::string_view args) {
    if (!mConfig.enabled) return false;

    std::string cmd(command);
    std::string argStr(args);

    // Parse command
    if (cmd == "/sethome" || cmd == "sethome") {
        return cmdSetHome(playerXuid, playerName, 0.0f, 0.0f, 0.0f, "");
    } else if (cmd == "/home" || cmd == "home") {
        return cmdHome(playerXuid, playerName);
    } else if (cmd == "/back" || cmd == "back") {
        return cmdBack(playerXuid, playerName);
    } else if (cmd == "/setwarp" || cmd == "setwarp") {
        return cmdSetWarp(playerXuid, playerName, argStr, 0.0f, 0.0f, 0.0f, "");
    } else if (cmd == "/warp" || cmd == "warp") {
        return cmdWarp(playerXuid, playerName, argStr);
    } else if (cmd == "/warps" || cmd == "warps") {
        return cmdListWarps(playerXuid);
    } else if (cmd == "/delwarp" || cmd == "delwarp") {
        return cmdDelWarp(playerXuid, playerName, argStr);
    }

    return false;
}

void PrivateHomeMod::onModMenuOpen() {
    // Mod Menu is handled by config schema
}

bool PrivateHomeMod::loadPlayerData(const std::string& xuid) {
    std::filesystem::path filePath = mPlayersDir / (xuid + ".json");
    if (!std::filesystem::exists(filePath)) return false;

    try {
        std::ifstream file(filePath);
        nlohmann::json j;
        file >> j;

        PlayerData data;
        data.xuid = xuid;
        data.playerName = j.value("playerName", "");
        data.homeDim = j.value("homeDim", "overworld");
        data.homeX = j.value("homeX", 0.0f);
        data.homeY = j.value("homeY", 0.0f);
        data.homeZ = j.value("homeZ", 0.0f);
        data.homeSet = j.value("homeSet", false);

        if (j.contains("warps") && j["warps"].is_object()) {
            for (auto& [warpName, warpData] : j["warps"].items()) {
                WarpData wd;
                wd.dim = warpData.value("dim", "overworld");
                wd.x = warpData.value("x", 0.0f);
                wd.y = warpData.value("y", 0.0f);
                wd.z = warpData.value("z", 0.0f);
                data.warps[warpName] = wd;
            }
        }

        mPlayerData[xuid] = data;
        return true;
    } catch (const std::exception& e) {
        getSelf().getLogger().error("Failed to load player data for {}: {}", xuid, e.what());
        return false;
    }
}

bool PrivateHomeMod::savePlayerData(const std::string& xuid) {
    std::filesystem::path filePath = mPlayersDir / (xuid + ".json");

    std::lock_guard<std::mutex> lock(mDataMutex);
    auto it = mPlayerData.find(xuid);
    if (it == mPlayerData.end()) return false;

    const auto& data = it->second;

    try {
        nlohmann::json j;
        j["playerName"] = data.playerName;
        j["homeDim"] = data.homeDim;
        j["homeX"] = data.homeX;
        j["homeY"] = data.homeY;
        j["homeZ"] = data.homeZ;
        j["homeSet"] = data.homeSet;

        nlohmann::json warpsJson;
        for (auto& [warpName, warpData] : data.warps) {
            nlohmann::json wd;
            wd["dim"] = warpData.dim;
            wd["x"] = warpData.x;
            wd["y"] = warpData.y;
            wd["z"] = warpData.z;
            warpsJson[warpName] = wd;
        }
        j["warps"] = warpsJson;

        std::ofstream file(filePath);
        file << j.dump(2);
        file.close();
        return true;
    } catch (const std::exception& e) {
        getSelf().getLogger().error("Failed to save player data for {}: {}", xuid, e.what());
        return false;
    }
}

bool PrivateHomeMod::isOp(const std::string& xuid) {
    // TODO: Check if player is OP via Preloader SDK API
    // For now, return false - OP check needs game-specific API
    return false;
}

bool PrivateHomeMod::hasPermission(const std::string& xuid) {
    if (!mConfig.home.opOnly) return true;
    return isOp(xuid);
}

bool PrivateHomeMod::cmdSetHome(const std::string& xuid, const std::string& playerName,
                                float x, float y, float z, const std::string& dim) {
    if (!hasPermission(xuid)) {
        getSelf().getLogger().warn("Player {} does not have permission to use /sethome", xuid);
        return false;
    }

    std::lock_guard<std::mutex> lock(mDataMutex);

    // Load player data if not loaded
    if (mPlayerData.find(xuid) == mPlayerData.end()) {
        loadPlayerData(xuid);
    }

    auto& data = mPlayerData[xuid];
    data.playerName = playerName;
    data.homeDim = dim;
    data.homeX = x;
    data.homeY = y;
    data.homeZ = z;
    data.homeSet = true;

    savePlayerData(xuid);
    return true;
}

bool PrivateHomeMod::cmdHome(const std::string& xuid, const std::string& playerName) {
    std::lock_guard<std::mutex> lock(mDataMutex);

    if (mPlayerData.find(xuid) == mPlayerData.end()) {
        loadPlayerData(xuid);
    }

    auto it = mPlayerData.find(xuid);
    if (it == mPlayerData.end() || !it->second.homeSet) {
        return false;
    }

    const auto& data = it->second;
    return teleportPlayer(xuid, playerName, data.homeX, data.homeY, data.homeZ, data.homeDim);
}

bool PrivateHomeMod::cmdBack(const std::string& xuid, const std::string& playerName) {
    // TODO: Implement /back command - return to last death/teleport location
    return false;
}

bool PrivateHomeMod::cmdSetWarp(const std::string& xuid, const std::string& warpName,
                                float x, float y, float z, const std::string& dim) {
    if (!hasPermission(xuid)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mDataMutex);

    if (mPlayerData.find(xuid) == mPlayerData.end()) {
        loadPlayerData(xuid);
    }

    auto& data = mPlayerData[xuid];

    // Check max warps
    if (data.warps.size() >= static_cast<size_t>(mConfig.home.maxWarpsPerPlayer) &&
        data.warps.find(warpName) == data.warps.end()) {
        return false;
    }

    WarpData wd;
    wd.dim = dim;
    wd.x = x;
    wd.y = y;
    wd.z = z;
    data.warps[warpName] = wd;

    savePlayerData(xuid);
    return true;
}

bool PrivateHomeMod::cmdWarp(const std::string& xuid, const std::string& warpName) {
    std::lock_guard<std::mutex> lock(mDataMutex);

    if (mPlayerData.find(xuid) == mPlayerData.end()) {
        loadPlayerData(xuid);
    }

    auto it = mPlayerData.find(xuid);
    if (it == mPlayerData.end()) return false;

    auto& data = it->second;
    auto warpIt = data.warps.find(warpName);
    if (warpIt == data.warps.end()) return false;

    const auto& wd = warpIt->second;
    return teleportPlayer(xuid, data.playerName, wd.x, wd.y, wd.z, wd.dim);
}

bool PrivateHomeMod::cmdListWarps(const std::string& xuid) {
    std::lock_guard<std::mutex> lock(mDataMutex);

    if (mPlayerData.find(xuid) == mPlayerData.end()) {
        loadPlayerData(xuid);
    }

    auto it = mPlayerData.find(xuid);
    if (it == mPlayerData.end()) return false;

    const auto& data = it->second;
    if (data.warps.empty()) return false;

    // Build warp list message
    std::string msg = "Warps: ";
    bool first = true;
    for (auto& [name, warp] : data.warps) {
        if (!first) msg += ", ";
        msg += name;
        first = false;
    }

    // TODO: Send message to player
    return true;
}

bool PrivateHomeMod::cmdDelWarp(const std::string& xuid, const std::string& warpName) {
    std::lock_guard<std::mutex> lock(mDataMutex);

    if (mPlayerData.find(xuid) == mPlayerData.end()) {
        loadPlayerData(xuid);
    }

    auto it = mPlayerData.find(xuid);
    if (it == mPlayerData.end()) return false;

    auto& data = it->second;
    auto warpIt = data.warps.find(warpName);
    if (warpIt == data.warps.end()) return false;

    data.warps.erase(warpIt);
    savePlayerData(xuid);
    return true;
}

bool PrivateHomeMod::teleportPlayer(const std::string& xuid, const std::string& playerName,
                                    float x, float y, float z, const std::string& dim) {
    // TODO: Implement actual teleport via Preloader SDK or game hook
    // This requires access to Minecraft's player teleport API
    // which is version-specific and not exposed by Preloader SDK directly
    getSelf().getLogger().warn("Teleport not yet implemented - need game hook API");
    return false;
}

void PrivateHomeMod::saveConfig() {
    if (mConfigFile) {
        mConfigFile->save();
    }
}

} // namespace privatehome