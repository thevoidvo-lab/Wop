#pragma once

#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <optional>

#include "mod/Config.h"
#include "mod/SpotifyAuth.h"
#include "mod/LyricsFetcher.h"
#include "mod/LyricsOverlay.h"

#include <pl/Mod.hpp>
#include <pl/Config.hpp>

namespace sky_lyrics {

class SkyLyricsMod {
public:
    static SkyLyricsMod& instance();

    SkyLyricsMod();

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load();
    bool enable();
    bool disable();
    bool unload();

    void startAuthFlow();
    void handleAuthCallback(std::string_view url);

    void startBackgroundWorker();
    void stopBackgroundWorker();

private:
    ll::mod::NativeMod& mSelf;
    ModConfig mConfig;

    std::unique_ptr<pl::config::ConfigFile<ModConfig>> mConfigFile;
    std::unique_ptr<SpotifyAuth> mAuth;
    std::unique_ptr<LyricsFetcher> mFetcher;
    std::unique_ptr<LyricsOverlay> mOverlay;

    std::thread mWorkerThread;
    std::atomic<bool> mWorkerRunning{false};
    std::string mPendingAuthUrl;

    void workerLoop();
    void fetchAndUpdateLyrics();
    void updateTrackProgress();

    void saveConfig();
    void showNotification(std::string_view title, std::string_view message);
};

} // namespace sky_lyrics