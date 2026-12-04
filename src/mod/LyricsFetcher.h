#pragma once

#include <string>
#include <vector>
#include <optional>
#include <chrono>
#include <functional>

#include "mod/Config.h"
#include "mod/SpotifyAuth.h"

namespace sky_lyrics {

struct LyricLine {
    int64_t timestamp_ms = 0;
    std::string text;
    std::string translation;
};

struct TrackInfo {
    std::string id;
    std::string name;
    std::string artist;
    std::string album;
    std::string album_art_url;
    int64_t duration_ms = 0;
    int64_t progress_ms = 0;
    bool is_playing = false;
};

struct LyricsResult {
    bool success = false;
    std::string error;
    TrackInfo track;
    std::vector<LyricLine> lines;
    bool is_synced = false;
};

class LyricsFetcher {
public:
    explicit LyricsFetcher(SpotifyAuth& auth);
    ~LyricsFetcher();

    LyricsResult fetchCurrentLyrics();
    LyricsResult fetchLyricsForTrack(std::string_view track_id, std::string_view artist, std::string_view title);
    LyricsResult searchLyrics(std::string_view artist, std::string_view title);

    using ProgressCallback = std::function<void(const std::string&)>;
    void setProgressCallback(ProgressCallback cb) { progress_cb_ = std::move(cb); }

private:
    SpotifyAuth& auth_;
    ProgressCallback progress_cb_;

    std::optional<TrackInfo> getCurrentTrack(const std::string& access_token);
    LyricsResult fetchSyncedLyrics(const std::string& track_id, const std::string& access_token);
    LyricsResult fetchFromLrclib(std::string_view artist, std::string_view title, std::string_view track_id = "");
    LyricsResult fetchFromSpotifyLyrics(const std::string& track_id, const std::string& access_token);
    std::vector<LyricLine> parseLrcFormat(std::string_view lrc_text);
    std::vector<LyricLine> parsePlainText(std::string_view text);
    int64_t parseTimestamp(std::string_view ts);

    void reportProgress(std::string_view msg) {
        if (progress_cb_) progress_cb_(std::string(msg));
    }
};

} // namespace sky_lyrics