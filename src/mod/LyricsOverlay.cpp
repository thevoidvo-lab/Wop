#include "mod/LyricsOverlay.h"

namespace sky_lyrics {

LyricsOverlay::LyricsOverlay(const LyricsDisplayConfig& display_config)
    : display_config_(display_config) {}

LyricsOverlay::~LyricsOverlay() = default;

void LyricsOverlay::setLyrics(const LyricsResult& result) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    current_lyrics_ = result;
}

void LyricsOverlay::updateProgress(int64_t progress_ms, bool is_playing) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    current_progress_ms_ = progress_ms;
    is_playing_ = is_playing;
}

void LyricsOverlay::updateConfig(const LyricsDisplayConfig& config) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    display_config_ = config;
}

} // namespace sky_lyrics