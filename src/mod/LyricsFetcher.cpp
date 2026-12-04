#include "mod/LyricsFetcher.h"
#include "mod/HttpClient.h"

#include <algorithm>
#include <sstream>
#include <cctype>
#include <unicode/utypes.h>
#include <unicode/uchardet.h>

namespace sky_lyrics {

static const std::string LRCLIB_API = "https://lrclib.net/api/get";
static const std::string SIMPMUSIC_API = "https://api.simpmusic.net/search";
static const std::string UNISON_API = "https://api.unison.ai/search";
static const std::string KUGOU_API = "https://mobilecdnak.kugou.com/v3/search/song";
static const std::string YOULYPLUS_API = "https://api.youslyrics.com/search";
static const std::string BETTERLYRICS_API = "https://api.betterlyrics.com/search";

LyricsFetcher::LyricsFetcher() {
    lang_pref_ = {"en", "ko", "zh", "ja", "ja-JP", "ko-KR", "zh-CN", "zh-TW"};
}

LyricsFetcher::~LyricsFetcher() = default;

LyricsResult LyricsFetcher::fetchLyrics(const TrackInfo& track) {
    reportProgress("Fetching lyrics for: " + track.title + " - " + track.artist);

    // Try sources in order of preference
    std::vector<LyricsResult> results;

    // 1. lrclib (community, good coverage)
    auto r1 = fetchFromLrclib(track.artist, track.title);
    if (r1.success && !r1.lines.empty()) {
        r1.track = track;
        results.push_back(r1);
    }

    // 2. simpmusic
    auto r2 = fetchFromSimpMusic(track.artist, track.title);
    if (r2.success && !r2.lines.empty()) {
        r2.track = track;
        results.push_back(r2);
    }

    // 3. Unison
    auto r3 = fetchFromUnison(track.artist, track.title);
    if (r3.success && !r3.lines.empty()) {
        r3.track = track;
        results.push_back(r3);
    }

    // 4. KuGou (good for C-pop)
    auto r4 = fetchFromKuGou(track.artist, track.title);
    if (r4.success && !r4.lines.empty()) {
        r4.track = track;
        results.push_back(r4);
    }

    // 5. YouLyPlus
    auto r5 = fetchFromYouLyPlus(track.artist, track.title);
    if (r5.success && !r5.lines.empty()) {
        r5.track = track;
        results.push_back(r5);
    }

    // 6. BetterLyrics
    auto r6 = fetchFromBetterLyrics(track.artist, track.title);
    if (r6.success && !r6.lines.empty()) {
        r6.track = track;
        results.push_back(r6);
    }

    // Pick best result based on language preference and synced status
    if (results.empty()) {
        LyricsResult result;
        result.success = true;
        result.track = track;
        result.error = "No lyrics found from any source";
        return result;
    }

    // Sort: prefer synced, then preferred language
    std::sort(results.begin(), results.end(), [this](const LyricsResult& a, const LyricsResult& b) {
        bool a_synced = a.is_synced;
        bool b_synced = b.is_synced;
        if (a_synced != b_synced) return a_synced;

        // Language preference
        int a_rank = -1, b_rank = -1;
        for (size_t i = 0; i < lang_pref_.size(); ++i) {
            if (a.language == lang_pref_[i]) a_rank = static_cast<int>(i);
            if (b.language == lang_pref_[i]) b_rank = static_cast<int>(i);
        }
        return a_rank > b_rank;
    });

    LyricsResult best = results[0];
    best.track = track;
    return best;
}

LyricsResult LyricsFetcher::searchLyrics(const std::string& artist, const std::string& title) {
    reportProgress("Searching lyrics database...");
    TrackInfo dummy;
    dummy.title = title;
    dummy.artist = artist;
    return fetchLyrics(dummy);
}

LyricsResult LyricsFetcher::fetchFromLrclib(const std::string& artist, const std::string& title) {
    HttpClient client;
    std::map<std::string, std::string> params = {
        {"artist_name", artist},
        {"track_name", title}
    };
    std::string url = HttpClient::buildUrl(LRCLIB_API, params);

    HttpResponse resp = client.get(url, {{"Accept", "application/json"}, {"User-Agent", "SkyLyrics/0.1.0"}});
    if (!resp.success() || resp.status_code != 200) {
        return {false, "", {}, {}, false};
    }

    auto json = HttpClient::parseJson(resp);
    if (!json) return {false, "", {}, {}, false};

    LyricsResult result;
    result.success = true;
    result.is_synced = json->value("syncedLyrics", "").size() > 0;
    result.source = "lrclib";
    result.language = detectLanguage(json->value("syncedLyrics", "") + json->value("plainLyrics", ""));

    if (result.is_synced) {
        result.lines = parseLrcFormat(json->value("syncedLyrics", ""));
    } else {
        result.lines = parsePlainText(json->value("plainLyrics", ""));
    }

    return result;
}

LyricsResult LyricsFetcher::fetchFromSimpMusic(const std::string& artist, const std::string& title) {
    HttpClient client;
    std::map<std::string, std::string> params = {
        {"q", artist + " " + title},
        {"type", "song"}
    };
    std::string url = HttpClient::buildUrl(SIMPMUSIC_API, params);

    HttpResponse resp = client.get(url, {{"Accept", "application/json"}, {"User-Agent", "SkyLyrics/0.1.0"}});
    if (!resp.success() || resp.status_code != 200) {
        return {false, "", {}, {}, false};
    }

    auto json = HttpClient::parseJson(resp);
    if (!json) return {false, "", {}, {}, false};

    LyricsResult result;
    result.success = true;
    result.source = "simpmusic";
    result.language = "en";

    // SimpMusic returns synced lyrics
    if (json->contains("lyrics") && json->at("lyrics").is_string()) {
        result.lines = parseLrcFormat(json->at("lyrics").get<std::string>());
        result.is_synced = true;
    } else if (json->contains("plainLyrics") && json->at("plainLyrics").is_string()) {
        result.lines = parsePlainText(json->at("plainLyrics").get<std::string>());
        result.is_synced = false;
    }

    return result;
}

LyricsResult LyricsFetcher::fetchFromUnison(const std::string& artist, const std::string& title) {
    HttpClient client;
    std::map<std::string, std::string> params = {
        {"q", artist + " " + title}
    };
    std::string url = HttpClient::buildUrl(UNISON_API, params);

    HttpResponse resp = client.get(url, {{"Accept", "application/json"}, {"User-Agent", "SkyLyrics/0.1.0"}});
    if (!resp.success() || resp.status_code != 200) {
        return {false, "", {}, {}, false};
    }

    auto json = HttpClient::parseJson(resp);
    if (!json) return {false, "", {}, {}, false};

    LyricsResult result;
    result.success = true;
    result.source = "unison";

    // Unison API format
    if (json->contains("tracks") && json->at("tracks").is_array() && !json->at("tracks").empty()) {
        auto& track = json->at("tracks")[0];
        if (track.contains("lyrics")) {
            result.lines = parseLrcFormat(track["lyrics"].get<std::string>());
            result.is_synced = true;
        }
        if (track.contains("language")) {
            result.language = track["language"].get<std::string>();
        }
    }

    return result;
}

LyricsResult LyricsFetcher::fetchFromKuGou(const std::string& artist, const std::string& title) {
    HttpClient client;
    std::map<std::string, std::string> params = {
        {"keyword", artist + " " + title},
        {"page", "1"},
        {"pagesize", "10"}
    };
    std::string url = HttpClient::buildUrl(KUGOU_API, params);

    HttpResponse resp = client.get(url, {{"Accept", "application/json"}, {"User-Agent", "SkyLyrics/0.1.0"}});
    if (!resp.success() || resp.status_code != 200) {
        return {false, "", {}, {}, false};
    }

    auto json = HttpClient::parseJson(resp);
    if (!json) return {false, "", {}, {}, false};

    LyricsResult result;
    result.success = true;
    result.source = "kugou";
    result.language = "zh";

    // KuGou returns song list, get first match
    if (json->contains("data") && json->at("data").contains("list") && json->at("data")["list"].is_array() && !json->at("data")["list"].empty()) {
        auto& song = json->at("data")["list"][0];
        if (song.contains("lyric")) {
            result.lines = parseLrcFormat(song["lyric"].get<std::string>());
            result.is_synced = true;
        }
        if (song.contains("lyric_t")) {
            result.lines = parsePlainText(song["lyric_t"].get<std::string>());
            result.is_synced = false;
        }
    }

    return result;
}

LyricsResult LyricsFetcher::fetchFromYouLyPlus(const std::string& artist, const std::string& title) {
    HttpClient client;
    std::map<std::string, std::string> params = {
        {"artist", artist},
        {"track", title}
    };
    std::string url = HttpClient::buildUrl(YOULYPLUS_API, params);

    HttpResponse resp = client.get(url, {{"Accept", "application/json"}, {"User-Agent", "SkyLyrics/0.1.0"}});
    if (!resp.success() || resp.status_code != 200) {
        return {false, "", {}, {}, false};
    }

    auto json = HttpClient::parseJson(resp);
    if (!json) return {false, "", {}, {}, false};

    LyricsResult result;
    result.success = true;
    result.source = "youlyplus";

    if (json->contains("lyrics")) {
        result.lines = parseLrcFormat(json->at("lyrics").get<std::string>());
        result.is_synced = true;
    }
    if (json->contains("language")) {
        result.language = json->at("language").get<std::string>();
    }

    return result;
}

LyricsResult LyricsFetcher::fetchFromBetterLyrics(const std::string& artist, const std::string& title) {
    HttpClient client;
    std::map<std::string, std::string> params = {
        {"q", artist + " - " + title}
    };
    std::string url = HttpClient::buildUrl(BETTERLYRICS_API, params);

    HttpResponse resp = client.get(url, {{"Accept", "application/json"}, {"User-Agent", "SkyLyrics/0.1.0"}});
    if (!resp.success() || resp.status_code != 200) {
        return {false, "", {}, {}, false};
    }

    auto json = HttpClient::parseJson(resp);
    if (!json) return {false, "", {}, {}, false};

    LyricsResult result;
    result.success = true;
    result.source = "betterlyrics";

    if (json->contains("lyrics")) {
        result.lines = parsePlainText(json->at("lyrics").get<std::string>());
        result.is_synced = false;
    }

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

        // Trim whitespace
        size_t first = line_text.find_first_not_of(" \t\r\n");
        if (first != std::string::npos) {
            size_t last = line_text.find_last_not_of(" \t\r\n");
            line_text = line_text.substr(first, last - first + 1);
        } else {
            line_text.clear();
        }

        if (!line_text.empty()) {
            LyricLine line;
            line.timestamp_ms = timestamp;
            line.text = line_text;
            lines.push_back(line);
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
    // Simple heuristic language detection
    // Check for CJK characters
    bool has_korean = false;
    bool has_chinese = false;
    bool has_japanese = false;
    bool has_latin = false;

    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c >= 0x80) {
            // Multi-byte UTF-8 sequence
            if (i + 2 < text.size()) {
                unsigned char c2 = static_cast<unsigned char>(text[i+1]);
                unsigned char c3 = static_cast<unsigned char>(text[i+2]);
                // Korean Hangul: U+AC00–U+D7AF (0xEA 0xB0 0x80 – 0xED 0x9C 0xBF)
                if (c == 0xEA && c2 >= 0xB0 && c2 <= 0x9C) {
                    has_korean = true;
                }
                // Chinese/Japanese: U+4E00–U+9FFF (0xE4 0xB8 0x80 – 0xE9 0xBF 0xBF)
                else if ((c == 0xE4 && c2 >= 0xB8) || (c >= 0xE5 && c <= 0xE8) || (c == 0xE9 && c2 <= 0xBF)) {
                    has_chinese = true;
                }
                // Japanese Hiragana/Katakana: U+3040–U+30FF (0xE3 0x81 0x80 – 0xE3 0x83 0xBF)
                else if (c == 0xE3 && c2 >= 0x81 && c2 <= 0x83) {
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