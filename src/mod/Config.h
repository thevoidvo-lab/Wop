#pragma once

#include <string>
#include <string_view>

#include <pl/Config.hpp>

namespace sky_lyrics {

struct SpotifyAuthConfig {
    std::string client_id = "";
    std::string client_secret = "";
    std::string redirect_uri = "skylyrics://callback";
    std::string access_token = "";
    std::string refresh_token = "";
    int64_t token_expiry = 0;
    bool pkce_enabled = true;
    std::string pkce_verifier = "";
    std::string pkce_challenge = "";
};

struct LyricsDisplayConfig {
    bool enabled = true;
    float x_position = 0.5f;
    float y_position = 0.85f;
    float scale = 1.0f;
    int max_lines = 4;
    int fade_distance = 2;
    uint32_t text_color = 0xFFFFFFFF;
    uint32_t highlight_color = 0xFFFFFF00;
    uint32_t background_color = 0x80000000;
    bool show_background = true;
    float background_padding = 8.0f;
    bool scroll_animation = true;
    float scroll_speed = 0.3f;
};

struct ModConfig {
    int version = 1;
    bool enabled = true;
    SpotifyAuthConfig auth;
    LyricsDisplayConfig display;
    std::string last_track_id = "";
    int64_t last_update = 0;
    int update_interval_ms = 5000;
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
        if (name == "auth")
            return {.title = "Spotify Authentication", .description = "Spotify API credentials and tokens."};
        if (name == "display")
            return {.title = "Lyrics Display", .description = "Lyrics overlay appearance settings."};
        if (name == "last_track_id")
            return {.title = "Last Track ID", .description = "Internal: last played track Spotify ID.", .readOnly = true};
        if (name == "last_update")
            return {.title = "Last Update", .description = "Internal: timestamp of last lyrics fetch.", .readOnly = true};
        if (name == "update_interval_ms")
            return {.title = "Update Interval (ms)", .description = "How often to check for track changes.", .minimum = 3000};
        return {};
    }
};

template <> struct pl::config::Schema<sky_lyrics::SpotifyAuthConfig> {
    static constexpr std::string_view title = "Spotify Authentication";
    static constexpr std::string_view description = "OAuth credentials and tokens for Spotify API access";

    static constexpr FieldSchema field(std::string_view name) {
        if (name == "client_id")
            return {.title = "Client ID", .description = "Your Spotify Developer App Client ID."};
        if (name == "client_secret")
            return {.title = "Client Secret", .description = "Your Spotify Developer App Client Secret."};
        if (name == "redirect_uri")
            return {.title = "Redirect URI", .description = "Must match Spotify App settings exactly.", .readOnly = true};
        if (name == "access_token")
            return {.title = "Access Token", .description = "Current OAuth access token (auto-managed).", .readOnly = true};
        if (name == "refresh_token")
            return {.title = "Refresh Token", .description = "Long-lived token for refreshing access (auto-managed).", .readOnly = true};
        if (name == "token_expiry")
            return {.title = "Token Expiry", .description = "Unix timestamp (ms) when access token expires.", .readOnly = true};
        if (name == "pkce_enabled")
            return {.title = "Use PKCE", .description = "Proof Key for Code Exchange.", .readOnly = true};
        if (name == "pkce_verifier")
            return {.title = "PKCE Verifier", .description = "", .readOnly = true};
        if (name == "pkce_challenge")
            return {.title = "PKCE Challenge", .description = "", .readOnly = true};
        return {};
    }
};

template <> struct pl::config::Schema<sky_lyrics::LyricsDisplayConfig> {
    static constexpr std::string_view title = "Lyrics Display Settings";
    static constexpr std::string_view description = "Customize how lyrics appear on screen";

    static constexpr FieldSchema field(std::string_view name) {
        if (name == "enabled")
            return {.title = "Show Lyrics", .description = "Toggle lyrics overlay on/off."};
        if (name == "x_position")
            return {.title = "Horizontal Position", .description = "0.0 = left, 0.5 = center, 1.0 = right.", .minimum = 0.0, .maximum = 1.0};
        if (name == "y_position")
            return {.title = "Vertical Position", .description = "0.0 = top, 1.0 = bottom.", .minimum = 0.0, .maximum = 1.0};
        if (name == "scale")
            return {.title = "Text Scale", .description = "Size multiplier for lyrics text.", .minimum = 0.5, .maximum = 3.0};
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
            return {.title = "Show Background", .description = "Draw semi-transparent background behind lyrics."};
        if (name == "background_padding")
            return {.title = "Background Padding", .description = "Padding around text in background.", .minimum = 0.0, .maximum = 50.0};
        if (name == "scroll_animation")
            return {.title = "Scroll Animation", .description = "Smooth transition between lyric lines."};
        if (name == "scroll_speed")
            return {.title = "Scroll Speed", .description = "Seconds per line transition.", .minimum = 0.05, .maximum = 2.0};
        return {};
    }
};