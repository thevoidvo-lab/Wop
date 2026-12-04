#pragma once

#include <string>
#include <mutex>
#include <chrono>

#include "mod/Config.h"
#include "mod/LyricsFetcher.h"

namespace sky_lyrics {

class LyricsOverlay {
public:
    explicit LyricsOverlay(const LyricsDisplayConfig& display_config);
    ~LyricsOverlay();

    void setLyrics(const LyricsResult& result);
    void updateProgress(int64_t progress_ms, bool is_playing);
    void updateConfig(const LyricsDisplayConfig& config);

private:
    mutable std::mutex data_mutex_;
    LyricsDisplayConfig display_config_;
    LyricsResult current_lyrics_;
    int64_t current_progress_ms_ = 0;
    bool is_playing_ = false;
};

} // namespace sky_lyrics