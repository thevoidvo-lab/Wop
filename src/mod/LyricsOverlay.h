#pragma once

#include <string>
#include <vector>
#include <optional>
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

    // Get current line for external use
    int getCurrentLineIndex() const { return current_line_; }
    const std::vector<LyricLine>& getLines() const { return layout_lines_; }

private:
    mutable std::mutex data_mutex_;
    LyricsDisplayConfig display_config_;
    LyricsResult current_lyrics_;
    int64_t current_progress_ms_ = 0;
    bool is_playing_ = false;
    std::vector<LyricLine> layout_lines_;
    int current_line_ = -1;
    float scroll_offset_ = 0.0f;
    float target_scroll_offset_ = 0.0f;
    std::chrono::steady_clock::time_point last_render_time_;

    float measureTextHeight(float scale) const;
    void layoutLines(float screen_width, float screen_height);
};

} // namespace sky_lyrics