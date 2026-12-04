#pragma once

#include <string>
#include <vector>
#include <optional>
#include <chrono>
#include <functional>

#include "mod/Config.h"

namespace sky_lyrics {

struct LyricLine {
    int64_t timestamp_ms = 0;
    std::string text;           // Original script (Korean, Chinese, Japanese, etc.)
    std::string romanized;      // Romanized version if available
    std::string translation;    // English translation if available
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
};

struct LyricsResult {
    bool success = false;
    std::string error;
    TrackInfo track;
    std::vector<LyricLine> lines;
    bool is_synced = false;     // true = timestamped, false = plain text
    std::string source;         // Which source provided the lyrics
    std::string language;       // Detected language (ko, zh, ja, en, etc.)
};

class LyricsFetcher {
public:
    explicit LyricsFetcher();
    ~LyricsFetcher();

    // Fetch current lyrics for the given track
    LyricsResult fetchLyrics(const TrackInfo& track);

    // Search lyrics by title and artist (fallback)
    LyricsResult searchLyrics(const std::string& artist, const std::string& title);

    // Set callback for progress updates
    using ProgressCallback = std::function<void(const std::string&)>;
    void setProgressCallback(ProgressCallback cb) { progress_cb_ = std::move(cb); }

    // Set preferred language preference order
    void setLanguagePreference(std::vector<std::string> langs) { lang_pref_ = std::move(langs); }

private:
    ProgressCallback progress_cb_;
    std::vector<std::string> lang_pref_ = {"en", "ko", "zh", "ja", "ja-JP", "ko-KR", "zh-CN", "zh-TW"};

    // Internal fetch methods (each source returns LyricsResult)
    LyricsResult fetchFromLrclib(const std::string& artist, const std::string& title);
    LyricsResult fetchFromSimpMusic(const std::string& artist, const std::string& title);
    LyricsResult fetchFromUnison(const std::string& artist, const std::string& title);
    LyricsResult fetchFromKuGou(const std::string& artist, const std::string& title);
    LyricsResult fetchFromYouLyPlus(const std::string& artist, const std::string& title);
    LyricsResult fetchFromBetterLyrics(const std::string& artist, const std::string& title);

    // Parsers
    std::vector<LyricLine> parseLrcFormat(std::string_view lrc_text);
    std::vector<LyricLine> parsePlainText(std::string_view text);
    int64_t parseTimestamp(std::string_view ts);

    // Detect language from text
    std::string detectLanguage(const std::string& text);

    void reportProgress(std::string_view msg) {
        if (progress_cb_) progress_cb_(std::string(msg));
    }
};

} // namespace sky_lyrics