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
    std::string text;
    std::string translation;
    std::string romanized;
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
    bool is_synced = false;
    std::string source;
    std::string language;
};

class LyricsFetcher {
public:
    explicit LyricsFetcher();
    ~LyricsFetcher();

    LyricsResult fetchLyrics(const TrackInfo& track);
    LyricsResult searchLyrics(const std::string& artist, const std::string& title);

    using ProgressCallback = std::function<void(const std::string&)>;
    void setProgressCallback(ProgressCallback cb) { progress_cb_ = std::move(cb); }

    void setLanguagePreference(std::vector<std::string> langs) { lang_pref_ = std::move(langs); }

    // Static parsers (useful for loading local LRC files)
    static std::vector<LyricLine> parseLrcFormat(std::string_view lrc_text);
    static std::vector<LyricLine> parsePlainText(std::string_view text);
    static int64_t parseTimestamp(std::string_view ts);
    static std::string detectLanguage(const std::string& text);

private:
    ProgressCallback progress_cb_;
    std::vector<std::string> lang_pref_ = {"en", "ko", "zh", "ja", "ja-JP", "ko-KR", "zh-CN", "zh-TW"};
};

} // namespace sky_lyrics