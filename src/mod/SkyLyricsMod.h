#pragma once

#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <optional>
#include <string>
#include <mutex>

#include "mod/Config.h"

#include <pl/Mod.hpp>
#include <pl/Config.hpp>

namespace sky_lyrics {

struct TrackInfo {
    std::string id;
    std::string title;
    std::string artist;
    std::string album;
    int64_t duration_ms = 0;
    int64_t progress_ms = 0;
    bool is_playing = false;
    int64_t update_time_ms = 0;
};

class LyricsOverlay; // forward declaration
class TcpServer;     // forward declaration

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

    // Called from JNI when MediaSession track changes (Java side calls this)
    void onTrackChanged(const char* title, const char* artist, const char* album,
                        int64_t duration_ms, int64_t progress_ms, bool is_playing);

    // Called from JNI every render tick (for 3D overlay)
    void onRenderTick(float tick_delta);

    // Background worker
    void startBackgroundWorker();
    void stopBackgroundWorker();

private:
    ll::mod::NativeMod& mSelf;
    ModConfig mConfig;

    // Components
    std::unique_ptr<pl::config::ConfigFile<ModConfig>> mConfigFile;
    std::unique_ptr<LyricsOverlay> mOverlay;
    std::unique_ptr<TcpServer> mTcpServer;

    // Background thread
    std::thread mWorkerThread;
    std::atomic<bool> mWorkerRunning{false};
    TrackInfo current_track_;
    std::mutex mDataMutex;

    // Worker loop
    void workerLoop();
    void fetchAndUpdateLyrics();

    // Config helpers
    void saveConfig();
    void showNotification(std::string_view title, std::string_view message);
};

} // namespace sky_lyrics