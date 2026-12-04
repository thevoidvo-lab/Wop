#pragma once

#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <optional>

#include "mod/Config.h"
#include "mod/JniMediaSession.h"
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

    // Lifecycle
    bool load();
    bool enable();
    bool disable();
    bool unload();

    // Called from JNI when MediaSession track changes
    void onTrackChanged(const char* title, const char* artist, const char* album,
                        int64_t duration_ms, int64_t progress_ms, bool is_playing);

    // Background worker
    void startBackgroundWorker();
    void stopBackgroundWorker();

private:
    ll::mod::NativeMod& mSelf;
    ModConfig mConfig;

    // Components
    std::unique_ptr<pl::config::ConfigFile<ModConfig>> mConfigFile;
    std::unique_ptr<JniMediaSession> jni_media_session_;
    std::unique_ptr<LyricsFetcher> mFetcher;
    std::unique_ptr<LyricsOverlay> mOverlay;

    // Background thread
    std::thread mWorkerThread;
    std::atomic<bool> mWorkerRunning{false};
    TrackInfo current_track_;

    // Worker loop
    void workerLoop();
    void fetchAndUpdateLyrics();

    // Config helpers
    void saveConfig();
    void showNotification(std::string_view title, std::string_view message);
};

} // namespace sky_lyrics