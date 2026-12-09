#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace sky_lyrics {

struct LyricLine {
    int64_t timestamp_ms = 0;
    std::string text;
    std::string translation;
    int y = 0;
    float height = 0.0f;
    float alpha = 1.0f;
    bool is_current = false;
};

struct TrackInfo {
    std::string id;
    std::string title;
    std::string artist;
    std::string album;
    std::string album_art_url;
    int64_t duration_ms = 0;
    int64_t progress_ms = 0;
    bool is_playing = false;
    int64_t update_time_ms = 0;
};

struct LyricsResult {
    bool success = false;
    std::string error;
    TrackInfo track;
    std::vector<LyricLine> lines;
    bool is_synced = false;
    std::string source;
    std::string language;
};

} // namespace sky_lyrics