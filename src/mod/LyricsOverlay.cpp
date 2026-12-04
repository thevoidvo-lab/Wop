#include "mod/LyricsOverlay.h"

#include <algorithm>
#include <cmath>

namespace sky_lyrics {

LyricsOverlay::LyricsOverlay(const LyricsDisplayConfig& display_config)
    : display_config_(display_config),
      last_render_time_(std::chrono::steady_clock::now()) {}

LyricsOverlay::~LyricsOverlay() = default;

void LyricsOverlay::setLyrics(const LyricsResult& result) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    current_lyrics_ = result;
    current_line_ = -1;
    layout_lines_.clear();
}

void LyricsOverlay::updateProgress(int64_t progress_ms, bool is_playing) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    current_progress_ms_ = progress_ms;
    is_playing_ = is_playing;

    if (is_playing && current_lyrics_.is_synced && !current_lyrics_.lines.empty()) {
        int new_line = -1;
        for (size_t i = 0; i < current_lyrics_.lines.size(); ++i) {
            if (current_lyrics_.lines[i].timestamp_ms <= current_progress_ms_) {
                new_line = static_cast<int>(i);
            } else {
                break;
            }
        }

        if (new_line != current_line_) {
            current_line_ = new_line;
            target_scroll_offset_ = -current_line_ * measureTextHeight(display_config_.scale);
        }
    }
}

void LyricsOverlay::updateConfig(const LyricsDisplayConfig& config) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    display_config_ = config;
    layout_lines_.clear();
}

float LyricsOverlay::measureTextHeight(float scale) const {
    return 14.0f * scale;
}

void LyricsOverlay::layoutLines(float screen_width, float screen_height) {
    layout_lines_.clear();

    if (current_lyrics_.lines.empty()) return;

    float line_height = measureTextHeight(display_config_.scale);
    float center_y = screen_height * display_config_.y_position;

    int start = 0;
    int end = static_cast<int>(current_lyrics_.lines.size());

    if (current_line_ >= 0) {
        start = std::max(0, current_line_ - display_config_.fade_distance);
        end = std::min(static_cast<int>(current_lyrics_.lines.size()),
                       current_line_ + display_config_.max_lines + display_config_.fade_distance);
    } else {
        end = std::min(end, display_config_.max_lines);
    }

    for (int i = start; i < end; ++i) {
        const auto& lyric = current_lyrics_.lines[i];
        LyricLine tl;
        tl.text = lyric.text;
        tl.translation = lyric.translation;
        tl.is_current = (i == current_line_);

        if (tl.is_current) {
            tl.alpha = 1.0f;
        } else {
            int dist = std::abs(i - current_line_);
            if (dist <= display_config_.fade_distance) {
                tl.alpha = 1.0f - (static_cast<float>(dist) / (display_config_.fade_distance + 1)) * 0.7f;
            } else {
                tl.alpha = 0.3f;
            }
        }

        float y_offset = (i - current_line_) * line_height + scroll_offset_;
        tl.y = center_y + y_offset;
        tl.height = line_height;

        layout_lines_.push_back(tl);
    }
}

} // namespace sky_lyrics