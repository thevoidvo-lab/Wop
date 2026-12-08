#include "mod/LyricsFetcher.h"

#include <algorithm>
#include <sstream>

namespace sky_lyrics {

static const std::string LRCLIB_API = "https://lrclib.net/api/get";
static const std::string LRCLIB_SEARCH = "https://lrclib.net/api/search";

LyricsFetcher::LyricsFetcher() {
    lang_pref_ = {"en", "ko", "zh", "ja", "ja-JP", "ko-KR", "zh-CN", "zh-TW"};
}

LyricsFetcher::~LyricsFetcher() = default;

LyricsResult LyricsFetcher::fetchLyrics(const TrackInfo& track) {
    reportProgress("Fetching lyrics for: " + track.name + " - " + track.artist);

    // Try lrclib first
    auto result = fetchFromLrclib(track.artist, track.name, track.id);
    if (result.success && !result.lines.empty()) {
        result.track = track;
        return result;
    }

    // Try other sources
    result = fetchFromSimpMusic(track.artist, track.name);
    if (result.success && !result.lines.empty()) {
        result.track = track;
        return result;
    }

    result = fetchFromUnison(track.artist, track.name);
    if (result.success && !result.lines.empty()) {
        result.track = track;
        return result;
    }

    result = fetchFromKuGou(track.artist, track.name);
    if (result.success && !result.lines.empty()) {
        result.track = track;
        return result;
    }

    result = fetchFromYouLyPlus(track.artist, track.name);
    if (result.success && !result.lines.empty()) {
        result.track = track;
        return result;
    }

    result = fetchFromBetterLyrics(track.artist, track.name);
    if (result.success && !result.lines.empty()) {
        result.track = track;
        return result;
    }

    result = fetchFromPaxsenix(track.artist, track.name);
    if (result.success && !result.lines.empty()) {
        result.track = track;
        return result;
    }

    // Nothing found
    result.success = true;
    result.track = track;
    result.error = "No lyrics found from any source";
    return result;
}

LyricsResult LyricsFetcher::searchLyrics(const std::string& artist, const std::string& title) {
    reportProgress("Searching lyrics database...");
    TrackInfo dummy;
    dummy.title = title;
    dummy.artist = artist;
    return fetchLyrics(dummy);
}

LyricsResult LyricsFetcher::fetchFromLrclib(const std::string& artist, const std::string& title, std::string_view track_id) {
    LyricsResult result;
    result.success = false;

    // Build URL
    std::string url = LRCLIB_API + "?artist_name=" + artist + "&track_name=" + title;
    if (!track_id.empty()) {
        url += "&spotify_id=" + track_id;
    }

    // In a real implementation, this would use cpp-httplib or similar
    // For now, return empty - actual HTTP fetching would need implementation
    result.error = "HTTP fetching not implemented in this build";
    return result;
}

LyricsResult LyricsFetcher::fetchFromSimpMusic(const std::string& artist, const std::string& title) {
    return {false, "", {}, {}, false, "simpMusic", "unknown"};
}

LyricsResult LyricsFetcher::fetchFromUnison(const std::string& artist, const std::string& title) {
    return {false, "", {}, {}, false, "unison", "unknown"};
}

LyricsResult LyricsFetcher::fetchFromKuGou(const std::string& artist, const std::string& title) {
    return {false, "", {}, {}, false, "kugou", "unknown"};
}

LyricsResult LyricsFetcher::fetchFromYouLyPlus(const std::string& artist, const std::string& title) {
    return {false, "", {}, {}, false, "youlyplus", "unknown"};
}

LyricsResult LyricsFetcher::fetchFromBetterLyrics(const std::string& artist, const std::string& title) {
    return {false, "", {}, {}, false, "betterlyrics", "unknown"};
}

LyricsResult LyricsFetcher::fetchFromPaxsenix(const std::string& artist, const std::string& title, const std::string& api_key) {
    LyricsResult result;
    result.success = false;
    result.source = "paxsenix";
    result.error = "Paxsenix requires API key and HTTP client";
    return result;
}

std::vector<LyricLine> LyricsFetcher::parseLrcFormat(std::string_view lrc_text) {
    std::vector<LyricLine> lines;
    std::string text(lrc_text);

    size_t pos = 0;
    while (pos < text.size()) {
        size_t bracket_start = text.find('[', pos);
        if (bracket_start == std::string::npos) break;

        size_t bracket_end = text.find(']', bracket_start);
        if (bracket_end == std::string::npos) break;

        std::string ts_str = text.substr(bracket_start + 1, bracket_end - bracket_start - 1);
        int64_t timestamp = parseTimestamp(ts_str);

        size_t text_start = bracket_end + 1;
        size_t next_bracket = text.find('[', text_start);
        std::string line_text = (next_bracket == std::string::npos)
            ? text.substr(text_start)
            : text.substr(text_start, next_bracket - text_start);

        size_t first = line_text.find_first_not_of(" \t\r\n");
        if (first != std::string::npos) {
            size_t last = line_text.find_last_not_of(" \t\r\n");
            line_text = line_text.substr(first, last - first + 1);
        } else {
            line_text.clear();
        }

        if (!line_text.empty()) {
            lines.push_back({timestamp, line_text, "", ""});
        }

        pos = bracket_end + 1;
    }

    return lines;
}

std::vector<LyricLine> LyricsFetcher::parsePlainText(std::string_view text) {
    std::vector<LyricLine> lines;
    std::string str(text);
    std::istringstream iss(str);
    std::string line;
    int64_t timestamp = 0;

    while (std::getline(iss, line)) {
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);
        if (!line.empty()) {
            lines.push_back({timestamp, line, "", ""});
            timestamp += 3000; // Estimate 3 seconds per line
        }
    }

    return lines;
}

int64_t LyricsFetcher::parseTimestamp(std::string_view ts) {
    std::string s(ts);
    int64_t timestamp = 0;
    size_t colon_pos = s.find(':');
    size_t dot_pos = s.find('.');
    if (colon_pos != std::string::npos) {
        int minutes = std::stoi(s.substr(0, colon_pos));
        size_t sec_start = colon_pos + 1;
        size_t sec_len = (dot_pos != std::string::npos) ? (dot_pos - sec_start) : std::string::npos;
        int seconds = std::stoi(s.substr(sec_start, sec_len));
        int ms = 0;
        if (dot_pos != std::string::npos) {
            std::string ms_str = s.substr(dot_pos + 1);
            if (ms_str.length() == 2) ms = std::stoi(ms_str) * 10;
            else if (ms_str.length() >= 3) ms = std::stoi(ms_str.substr(0, 3));
        }
        timestamp = (int64_t)(minutes * 60 + seconds) * 1000 + ms;
    }
    return timestamp;
}

std::string LyricsFetcher::detectLanguage(const std::string& text) {
    bool has_korean = false;
    bool has_chinese = false;
    bool has_japanese = false;
    bool has_latin = false;

    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c >= 0x80) {
            if (i + 2 < text.size()) {
                unsigned char c2 = static_cast<unsigned char>(text[i+1]);
                unsigned char c3 = static_cast<unsigned char>(text[i+2]);
                if (c == 0xEA && c2 >= 0xB0 && c2 <= 0x9C) {
                    has_korean = true;
                } else if ((c == 0xE4 && c2 >= 0xB8) || (c >= 0xE5 && c <= 0xE8) || (c == 0xE9 && c2 <= 0xBF)) {
                    has_chinese = true;
                } else if (c == 0xE3 && c2 >= 0x81 && c2 <= 0x83) {
                    has_japanese = true;
                }
                i += 2;
            }
        } else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            has_latin = true;
        }
    }

    if (has_korean) return "ko";
    if (has_chinese) return "zh";
    if (has_japanese) return "ja";
    if (has_latin) return "en";
    return "unknown";
}

} // namespace sky_lyrics