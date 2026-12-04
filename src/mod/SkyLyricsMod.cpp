#include "mod/SkyLyricsMod.h"

#include <pl/Mod.hpp>
#include <pl/Config.hpp>
#include <pl/Logger.hpp>

#include <filesystem>
#include <thread>
#include <chrono>
#include <memory>

namespace sky_lyrics {

SkyLyricsMod& SkyLyricsMod::instance() {
    static SkyLyricsMod instance;
    return instance;
}

SkyLyricsMod::SkyLyricsMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool SkyLyricsMod::load() {
    auto& self = getSelf();
    self.getLogger().debug("Loading SkyLyrics...");

    std::error_code ec;
    std::filesystem::create_directories(self.getDataDir(), ec);
    if (ec) {
        self.getLogger().error("Failed to create data directory {}: {}", self.getDataDir().string(), ec.message());
        return false;
    }

    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) {
        self.getLogger().error("Failed to create config directory {}: {}", self.getConfigDir().string(), ec.message());
        return false;
    }

    mConfigFile.reset(new pl::config::ConfigFile<ModConfig>());
    if (!mConfigFile->load()) {
        self.getLogger().warn("Failed to load typed config, using defaults");
    }
    mConfig = mConfigFile->value();

    jni_media_session_ = std::make_unique<JniMediaSession>(nullptr);
    // JNI init will be called from Java side via JNI_OnLoad or similar

    mFetcher = std::make_unique<LyricsFetcher>();
    mFetcher->setProgressCallback([this](const std::string& msg) {
        getSelf().getLogger().debug("LyricsFetcher: {}", msg);
    });

    mOverlay = std::make_unique<LyricsOverlay>(mConfig.display);

    self.getLogger().info("Loaded SkyLyrics v{} from {}", self.getVersion(), self.getModDir().string());
    return true;
}

bool SkyLyricsMod::enable() {
    auto& self = getSelf();
    self.getLogger().debug("Enabling SkyLyrics...");

    if (!mConfig.enabled) {
        self.getLogger().info("SkyLyrics is disabled by config");
        return true;
    }

    startBackgroundWorker();

    self.getLogger().info("SkyLyrics enabled");
    return true;
}

bool SkyLyricsMod::disable() {
    auto& self = getSelf();
    self.getLogger().debug("Disabling SkyLyrics...");

    stopBackgroundWorker();

    self.getLogger().info("SkyLyrics disabled");
    return true;
}

bool SkyLyricsMod::unload() {
    auto& self = getSelf();
    self.getLogger().debug("Unloading SkyLyrics...");

    stopBackgroundWorker();
    mConfigFile.reset();

    self.getLogger().info("SkyLyrics unloaded");
    return true;
}

void SkyLyricsMod::onTrackChanged(const char* title, const char* artist, const char* album,
                                  int64_t duration_ms, int64_t progress_ms, bool is_playing) {
    auto& self = getSelf();
    self.getLogger().debug("Track changed: {} - {}", title ? title : "unknown", artist ? artist : "unknown");

    current_track_.title = title ? title : "";
    current_track_.artist = artist ? artist : "";
    current_track_.album = album ? album : "";
    current_track_.duration_ms = duration_ms;
    current_track_.progress_ms = progress_ms;
    current_track_.is_playing = is_playing;

    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
    current_track_.update_time_ms = now;

    mOverlay->updateProgress(progress_ms, is_playing);

    // Fetch lyrics for new track
    fetchAndUpdateLyrics();
}

void SkyLyricsMod::startBackgroundWorker() {
    if (mWorkerRunning) return;

    mWorkerRunning = true;
    mWorkerThread = std::thread(&SkyLyricsMod::workerLoop, this);
}

void SkyLyricsMod::stopBackgroundWorker() {
    if (!mWorkerRunning) return;

    mWorkerRunning = false;
    if (mWorkerThread.joinable()) {
        mWorkerThread.join();
    }
}

void SkyLyricsMod::workerLoop() {
    auto& self = getSelf();
    self.getLogger().debug("Background worker started");

    auto last_fetch = std::chrono::steady_clock::now();

    while (mWorkerRunning) {
        auto now = std::chrono::steady_clock::now();

        auto fetch_interval = std::chrono::milliseconds(mConfig.update_interval_ms);
        if (now - last_fetch >= fetch_interval) {
            fetchAndUpdateLyrics();
            last_fetch = now;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    self.getLogger().debug("Background worker stopped");
}

void SkyLyricsMod::fetchAndUpdateLyrics() {
    auto& self = getSelf();

    if (!mConfig.enabled) return;

    auto result = mFetcher->fetchLyrics(current_track_);

    if (result.success) {
        self.getLogger().info("Lyrics fetched from {}", result.source);
        mOverlay->setLyrics(result);
    } else {
        self.getLogger().warn("Lyrics fetch failed: {}", result.error);
    }
}

void SkyLyricsMod::saveConfig() {
    if (mConfigFile) {
        mConfigFile->save();
    }
}

void SkyLyricsMod::showNotification(std::string_view title, std::string_view message) {
    auto& self = getSelf();
    self.getLogger().info("[Notification] {}: {}", title, message);
}

} // namespace sky_lyrics