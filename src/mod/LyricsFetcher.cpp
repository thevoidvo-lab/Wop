#include "mod/LyricsFetcher.h"

#include <algorithm>
#include <sstream>

namespace sky_lyrics {

LyricsFetcher::LyricsFetcher(SpotifyAuth& auth) : auth_(auth) {}

LyricsFetcher::~LyricsFetcher() = default;

LyricsResult LyricsFetcher::fetchCurrentLyrics() {
    auto token = auth_.getValidAccessToken();
    if (!token) {
        return {false, "Not authenticated with Spotify", {}, {}, false};
    }

    // HTTPS requests require OpenSSL which is not available in Android NDK sysroot
    // For now, return placeholder result
    return {false, "Lyrics fetching requires HTTPS/OpenSSL not available in NDK", {}, {}, false};
}

LyricsResult LyricsFetcher::fetchLyricsForTrack(std::string_view track_id, std::string_view artist, std::string_view title) {
    return {false, "Lyrics fetching requires HTTPS/OpenSSL not available in NDK", {}, {}, false};
}

LyricsResult LyricsFetcher::searchLyrics(std::string_view artist, std::string_view title) {
    return {false, "Lyrics fetching requires HTTPS/OpenSSL not available in NDK", {}, {}, false};
}

std::optional<TrackInfo> LyricsFetcher::getCurrentTrack(const std::string& access_token) {
    return std::nullopt;
}

LyricsResult LyricsFetcher::fetchSyncedLyrics(const std::string& track_id, const std::string& access_token) {
    return {false, "", {}, {}, false};
}

LyricsResult LyricsFetcher::fetchFromLrclib(std::string_view artist, std::string_view title, std::string_view track_id) {
    return {false, "", {}, {}, false};
}

LyricsResult LyricsFetcher::fetchFromSpotifyLyrics(const std::string& track_id, const std::string& access_token) {
    return {false, "", {}, {}, false};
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
        int64_t timestamp = 0;
        size_t colon_pos = ts_str.find(':');
        size_t dot_pos = ts_str.find('.');
        if (colon_pos != std::string::npos) {
            int minutes = std::stoi(ts_str.substr(0, colon_pos));
            size_t sec_start = colon_pos + 1;
            size_t sec_len = (dot_pos != std::string::npos) ? (dot_pos - sec_start) : std::string::npos;
            int seconds = std::stoi(ts_str.substr(sec_start, sec_len));
            int ms = 0;
            if (dot_pos != std::string::npos) {
                std::string ms_str = ts_str.substr(dot_pos + 1);
                if (ms_str.length() == 2) ms = std::stoi(ms_str) * 10;
                else if (ms_str.length() >= 3) ms = std::stoi(ms_str.substr(0, 3));
            }
            timestamp = (int64_t)(minutes * 60 + seconds) * 1000 + ms;
        }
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
            lines.push_back({timestamp, line_text, ""});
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
            lines.push_back({timestamp, line, ""});
            timestamp += 3000;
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

} // namespace sky_lyrics