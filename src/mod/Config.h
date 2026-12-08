#pragma once

#include <string>
#include <string_view>

#include <pl/Config.hpp>

namespace sky_lyrics {

struct LyricsDisplayConfig {
    bool enabled = true;
    float x_position = 0.5f;   // 0.0 left, 0.5 center, 1.0 right
    float y_position = 0.15f;  // 0.0 top, 1.0 bottom
    float scale = 1.5f;
    int max_lines = 6;
    int fade_distance = 3;
    uint32_t text_color = 0xFFFFFFFF;
    uint32_t highlight_color = 0x00FFFFFF;
    uint32_t background_color = 0x40000000;
    bool show_background = true;
    float background_padding = 12.0f;
    bool scroll_animation = true;
    float scroll_speed = 0.4f;
    bool render_3d = false; // experimental 3D world render (sky)
};

struct ModConfig {
    int version = 1;
    bool enabled = true;
    LyricsDisplayConfig display;
    std::string last_track_id = "";
    int64_t last_update = 0;
    int update_interval_ms = 5000;
    std::string paxsenix_api_key = "";
    std::string source_priority = "lrclib,kugou,netease,genius,musixmatch,youtube,paxsenix";
    std::string language_pref = "en,ko,zh,ja";
};

nlohmann::json makeDefaultConfigJson();
nlohmann::json makeConfigSchemaJson();

} // namespace sky_lyrics

template <> struct pl::config::Schema<sky_lyrics::ModConfig> {
    static constexpr std::string_view title = "SkyLyrics Configuration";
    static constexpr std::string_view description = "Spotify lyrics overlay for Minecraft Bedrock on Android";

    static constexpr FieldSchema field(std::string_view name) {
        using namespace sky_lyrics;
        if (name == "version")
            return {.title = "Config Version", .description = "", .readOnly = true};
        if (name == "enabled")
            return {.title = "Enabled", .description = "Master toggle for SkyLyrics mod."};
        if (name == "display")
            return {.title = "Lyrics Display", .description = "Lyrics overlay appearance settings."};
        if (name == "last_track_id")
            return {.title = "Last Track ID", .description = "Internal: last played track ID.", .readOnly = true};
        if (name == "last_update")
            return {.title = "Last Update", .description = "Internal: timestamp of last lyrics fetch.", .readOnly = true};
        if (name == "update_interval_ms")
            return {.title = "Update Interval (ms)", .description = "How often to check for track changes.", .minimum = 3000};
        if (name == "paxsenix_api_key")
            return {.title = "Paxsenix API Key", .description = "Your Paxsenix API key (optional).", .isSecret = true};
        if (name == "source_priority")
            return {.title = "Lyrics Source Priority", .description = "Comma-separated source order (lrclib,kugou,netease,paxsenix,...)"};
        if (name == "language_pref")
            return {.title = "Language Preference", .description = "Preferred language codes (en,ko,zh,ja)."};
        return {};
    }
};

template <> struct pl::config::Schema<sky_lyrics::LyricsDisplayConfig> {
    static constexpr std::string_view title = "Lyrics Display Settings";
    static constexpr std::string_view description = "Customize how lyrics appear on screen";

    static constexpr FieldSchema field(std::string_view name) {
        if (name == "enabled")
            return {.title = "Show Lyrics", .description = "Toggle overlay on/off."};
        if (name == "x_position")
            return {.title = "Horizontal Position", .description = "0.0 = left, 0.5 = center, 1.0 = right.", .minimum = 0.0, .maximum = 1.0};
        if (name == "y_position")
            return {.title = "Vertical Position", .description = "0.0 = top, 1.0 = bottom.", .minimum = 0.0, .maximum = 1.0};
        if (name == "scale")
            return {.title = "Text Scale", .description = "Size multiplier.", .minimum = 0.5, .maximum = 5.0};
        if (name == "max_lines")
            return {.title = "Max Visible Lines", .description = "Number of lyric lines shown at once.", .minimum = 1, .maximum = 10};
        if (name == "fade_distance")
            return {.title = "Fade Distance", .description = "Lines before/after current to show faded.", .minimum = 0, .maximum = 5};
        if (name == "text_color")
            return {.title = "Text Color", .description = "ARGB color for normal lyrics text."};
        if (name == "highlight_color")
            return {.title = "Highlight Color", .description = "ARGB color for current line."};
        if (name == "background_color")
            return {.title = "Background Color", .description = "ARGB color for text background."};
        if (name == "show_background")
            return {.title = "Show Background", .description = "Draw background behind lyrics."};
        if (name == "background_padding")
            return {.title = "Background Padding", .description = "Padding in pixels.", .minimum = 0.0, .maximum = 100.0};
        if (name == "scroll_animation")
            return {.title = "Scroll Animation", .description = "Smooth transition between lyric lines."};
        if (name == "scroll_speed")
            return {.title = "Scroll Speed", .description = "Seconds per line transition.", .minimum = 0.05, .maximum = 2.0};
        if (name == "render_3d")
            return {.title = "3D Sky Render", .description = "Experimental: render lyrics in 3D world space (sky). May not work on all MCBE versions."};
        return {};
    }
};