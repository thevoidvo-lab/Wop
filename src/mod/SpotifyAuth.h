#pragma once

#include <string>
#include <optional>
#include <chrono>
#include <functional>
#include <utility>

#include "mod/Config.h"

namespace sky_lyrics {

struct AuthResult {
    bool success = false;
    std::string access_token;
    std::string refresh_token;
    int64_t expires_in = 0;
    std::string error;
};

class SpotifyAuth {
public:
    explicit SpotifyAuth(const SpotifyAuthConfig& config);
    ~SpotifyAuth();

    std::string startAuthorization();
    AuthResult handleCallback(std::string_view code);
    AuthResult refreshAccessToken();
    std::optional<std::string> getValidAccessToken();
    bool isAuthenticated() const;
    void logout();

    static std::pair<std::string, std::string> generatePkce();

    using TokenUpdateCallback = std::function<void(const SpotifyAuthConfig&)>;
    void setTokenUpdateCallback(TokenUpdateCallback cb) { token_update_cb_ = std::move(cb); }

private:
    SpotifyAuthConfig config_;
    TokenUpdateCallback token_update_cb_;

    void saveTokens(const std::string& access_token, const std::string& refresh_token, int expires_in);
};

} // namespace sky_lyrics