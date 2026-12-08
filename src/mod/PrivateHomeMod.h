#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <thread>
#include <atomic>
#include <chrono>
#include <filesystem>

#include "mod/Config.h"

#include <pl/Mod.hpp>
#include <pl/Config.hpp>

namespace privatehome {

struct PlayerData {
    std::string xuid;
    std::string playerName;
    std::string homeDim;
    float homeX = 0.0f;
    float homeY = 0.0f;
    float homeZ = 0.0f;
    bool homeSet = false;
    std::unordered_map<std::string, struct WarpData> warps;
};

struct WarpData {
    std::string dim;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct ModConfig {
    int version = 1;
    bool enabled = true;
    HomeConfig home;
};

class PrivateHomeMod {
public:
    static PrivateHomeMod& instance();

    PrivateHomeMod();

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    // Lifecycle
    bool load();
    bool enable();
    bool disable();
    bool unload();

    // Called when a player sends a chat command
    bool onCommand(std::string_view playerXuid, std::string_view playerName,
                   std::string_view command, std::string_view args);

    // Mod Menu callbacks
    void onModMenuOpen();

private:
    ll::mod::NativeMod& mSelf;
    ModConfig mConfig;

    // Components
    std::unique_ptr<pl::config::ConfigFile<ModConfig>> mConfigFile;

    // Player data storage
    std::unordered_map<std::string, PlayerData> mPlayerData;
    std::mutex mDataMutex;

    // File paths
    std::filesystem::path mDataDir;
    std::filesystem::path mPlayersDir;

    // Helpers
    bool loadPlayerData(const std::string& xuid);
    bool savePlayerData(const std::string& xuid);
    bool isOp(const std::string& xuid);
    bool hasPermission(const std::string& xuid);

    // Command handlers
    bool cmdSetHome(const std::string& xuid, const std::string& playerName,
                    float x, float y, float z, const std::string& dim);
    bool cmdHome(const std::string& xuid, const std::string& playerName);
    bool cmdBack(const std::string& xuid, const std::string& playerName);
    bool cmdSetWarp(const std::string& xuid, const std::string& warpName,
                    float x, float y, float z, const std::string& dim);
    bool cmdWarp(const std::string& xuid, const std::string& warpName);
    bool cmdWarps(const std::string& xuid);
    bool cmdDelWarp(const std::string& xuid, const std::string& warpName);
    bool cmdListWarps(const std::string& xuid);

    // Teleport helper
    bool teleportPlayer(const std::string& xuid, const std::string& playerName,
                        float x, float y, float z, const std::string& dim);

    // Config helpers
    void saveConfig();
};

} // namespace privatehome