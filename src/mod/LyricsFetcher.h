#pragma once

#include <string>
#include <vector>
#include <optional>
#include <chrono>
#include <functional>

#include "mod/Types.h"

namespace sky_lyrics {

class LyricsFetcher {
public:
    explicit LyricsFetcher();
    ~LyricsFetcher();

    LyricsResult fetchLyrics(const TrackInfo& track);
    LyricsResult searchLyrics(const std::string& artist, const std::string& title);

    using ProgressCallback = std::function<void(const std::string&)>;
    void setProgressCallback(ProgressCallback cb) { progress_cb_ = std::move(cb); }

private:
    ProgressCallback progress_cb_;
    std::vector<std::string> lang_pref_ = {"en", "ko", "zh", "ja", "ja-JP", "ko-KR", "zh-CN", "zh-TW"};

    LyricsResult fetchFromLrclib(const std::string& artist, const std::string& title);
    LyricsResult fetchFromSimpMusic(const std::string& artist, const std::string& title);
    LyricsResult fetchFromUnison(const std::string& artist, const std::string& title);
    LyricsResult fetchFromKuGou(const std::string& artist, const std::string& title);
    LyricsResult fetchFromYouLyPlus(const std::string& artist, const std::string& title);
    LyricsResult fetchFromBetterLyrics(const std::string& artist, const std::string& title);
    LyricsResult fetchFromPaxsenix(const std::string& artist, const std::string& title);

    static std::vector<LyricLine> parseLrcFormat(std::string_view lrc_text);
    static std::vector<LyricLine> parsePlainText(std::string_view text);
    static int64_t parseTimestamp(std::string_view ts);
    static std::string detectLanguage(const std::string& text);

    void reportProgress(std::string_view msg) {
        if (progress_cb_) progress_cb_(std::string(msg));
    }
};

} // namespace sky_lyrics