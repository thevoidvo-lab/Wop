#include "mod/SkyLyricsMod.h"

#include <pl/Mod.hpp>
#include <pl/Config.hpp>
#include <pl/Logger.hpp>

#include <filesystem>
#include <thread>
#include <chrono>
#include <sstream>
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

    mAuth = std::make_unique<SpotifyAuth>(mConfig.auth);
    mAuth->setTokenUpdateCallback([this](const SpotifyAuthConfig& config) {
        mConfig.auth = config;
        saveConfig();
    });

    mFetcher = std::make_unique<LyricsFetcher>(*mAuth);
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

    if (mAuth->isAuthenticated()) {
        startBackgroundWorker();
    } else {
        self.getLogger().info("Not authenticated with Spotify.");
    }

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

void SkyLyricsMod::startAuthFlow() {
    auto& self = getSelf();

    if (mConfig.auth.client_id.empty() || mConfig.auth.client_secret.empty()) {
        showNotification("SkyLyrics", "Please set Client ID and Client Secret first");
        return;
    }

    std::string auth_url = mAuth->startAuthorization();
    if (auth_url.empty()) {
        showNotification("SkyLyrics", "Failed to generate auth URL");
        return;
    }

    mPendingAuthUrl = auth_url;

    self.getLogger().info("Auth URL: {}", auth_url);
    showNotification("SkyLyrics Auth", "Open auth URL in browser");
}

void SkyLyricsMod::handleAuthCallback(std::string_view url) {
    std::string url_str(url);
    size_t code_pos = url_str.find("code=");
    if (code_pos == std::string::npos) {
        showNotification("SkyLyrics", "Invalid callback URL");
        return;
    }

    size_t code_start = code_pos + 5;
    size_t code_end = url_str.find('&', code_start);
    if (code_end == std::string::npos) code_end = url_str.length();

    std::string code = url_str.substr(code_start, code_end - code_start);

    auto& self = getSelf();
    self.getLogger().info("Received auth callback with code");

    auto result = mAuth->handleCallback(code);
    if (result.success) {
        showNotification("SkyLyrics", "Auth code received. Token exchange needs OpenSSL.");
        self.getLogger().info("Spotify auth callback processed");
    } else {
        showNotification("SkyLyrics", "Auth failed: " + result.error);
        self.getLogger().error("Auth failed: {}", result.error);
    }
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

    if (!mAuth->isAuthenticated()) return;
    if (!mConfig.enabled) return;

    auto result = mFetcher->fetchCurrentLyrics();

    if (result.success) {
        if (result.track.id != mConfig.last_track_id) {
            mConfig.last_track_id = result.track.id;
            mConfig.last_update = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()
            ).count();
            saveConfig();
        }
        mOverlay->setLyrics(result);
    }
}

void SkyLyricsMod::updateTrackProgress() {
    // Not implemented without HTTP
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