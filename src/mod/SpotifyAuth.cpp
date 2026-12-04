#include "mod/SpotifyAuth.h"

#include <random>
#include <chrono>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>

namespace sky_lyrics {

static const std::string SPOTIFY_AUTH_URL = "https://accounts.spotify.com/authorize";
static const std::string SPOTIFY_TOKEN_URL = "https://accounts.spotify.com/api/token";
static const std::string SPOTIFY_SCOPES = "user-read-currently-playing user-read-playback-state user-read-recently-played";

// Simple base64url encode (no padding)
static std::string base64url_encode(const unsigned char* data, size_t len) {
    static const char* b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t triple = 0;
        size_t chunk = std::min<size_t>(3, len - i);
        for (size_t j = 0; j < chunk; ++j) triple = (triple << 8) | data[i + j];
        triple <<= (3 - chunk) * 8;
        for (int j = 3; j >= 0; --j) {
            size_t idx = i * 4 / 3 + j;
            if (idx < ((len + 2) / 3) * 4 && (j < chunk || i + j / 2 < len)) {
                out.push_back(b64[(triple >> (j * 6)) & 0x3F]);
            }
        }
    }
    while (!out.empty() && out.back() == '=') out.pop_back();
    return out;
}

// Simple SHA-256 implementation (no OpenSSL dependency)
static void sha256_transform(uint32_t state[8], const uint8_t block[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = (uint32_t)block[i*4] << 24 | (uint32_t)block[i*4+1] << 16 |
               (uint32_t)block[i*4+2] << 8  | (uint32_t)block[i*4+3];
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = ((w[i-15] >> 7 | w[i-15] << 25) ^ (w[i-15] >> 18 | w[i-15] << 14) ^ (w[i-15] >> 3));
        uint32_t s1 = ((w[i-2] >> 17 | w[i-2] << 15) ^ (w[i-2] >> 19 | w[i-2] << 13) ^ (w[i-2] >> 10));
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=state[0],b=state[1],c=state[2],d=state[3],e=state[4],f=state[5],g=state[6],h=state[7];
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    for (int i = 0; i < 64; ++i) {
        uint32_t s1 = ((e >> 6 | e << 26) ^ (e >> 11 | e << 21) ^ (e >> 25 | e << 7));
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t temp1 = h + s1 + ch + k[i] + w[i];
        uint32_t s0 = ((a >> 2 | a << 30) ^ (a >> 13 | a << 19) ^ (a >> 22 | a << 10));
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = s0 + maj;
        h=g; g=f; f=e; e=d+temp1; d=c; c=b; b=a; a=temp1+temp2;
    }
    state[0]+=a; state[1]+=b; state[2]+=c; state[3]+=d;
    state[4]+=e; state[5]+=f; state[6]+=g; state[7]+=h;
}

static std::string sha256_base64url(const std::string& input) {
    uint32_t state[8] = {
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };
    std::string msg = input;
    uint64_t bit_len = input.size() * 8;
    msg.push_back(0x80);
    while (msg.size() % 64 != 56) msg.push_back(0);
    for (int i = 7; i >= 0; --i)
        msg.push_back((uint8_t)(bit_len >> (i * 8)));
    for (size_t i = 0; i < msg.size(); i += 64)
        sha256_transform(state, (const uint8_t*)msg.data() + i);
    uint8_t hash[32];
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 4; ++j)
            hash[i*4+j] = (uint8_t)(state[i] >> (24 - j*8));
    return base64url_encode(hash, 32);
}

SpotifyAuth::SpotifyAuth(const SpotifyAuthConfig& config) : config_(config) {}

SpotifyAuth::~SpotifyAuth() = default;

std::pair<std::string, std::string> SpotifyAuth::generatePkce() {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<> dis(0, 61);
    static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";

    std::string verifier;
    verifier.resize(64);
    for (size_t i = 0; i < 64; ++i) verifier[i] = chars[dis(gen)];

    std::string challenge = sha256_base64url(verifier);

    return {verifier, challenge};
}

std::string SpotifyAuth::startAuthorization() {
    if (config_.client_id.empty()) return "";

    auto [verifier, challenge] = generatePkce();
    config_.pkce_verifier = verifier;
    config_.pkce_challenge = challenge;
    config_.pkce_enabled = true;

    std::ostringstream url;
    url << SPOTIFY_AUTH_URL << "?";
    url << "client_id=" << config_.client_id;
    url << "&response_type=code";
    url << "&redirect_uri=" << config_.redirect_uri;
    url << "&scope=" << SPOTIFY_SCOPES;
    url << "&code_challenge_method=S256";
    url << "&code_challenge=" << challenge;
    url << "&show_dialog=true";

    return url.str();
}

AuthResult SpotifyAuth::handleCallback(std::string_view code) {
    if (code.empty() || config_.client_id.empty() || config_.pkce_verifier.empty()) {
        return {false, "", "", 0, "Invalid callback parameters"};
    }

    // Token exchange requires HTTPS which needs OpenSSL - not available in NDK sysroot
    // For now, store the code and indicate that manual token exchange is needed
    config_.access_token = "PENDING_TOKEN_EXCHANGE";
    config_.refresh_token = "";
    config_.token_expiry = 0;

    return {true, "", "", 0, "Token exchange requires HTTPS/OpenSSL not available in NDK"};
}

AuthResult SpotifyAuth::refreshAccessToken() {
    if (config_.refresh_token.empty() || config_.client_id.empty()) {
        return {false, "", "", 0, "No refresh token available"};
    }

    return {false, "", "", 0, "Token refresh requires HTTPS/OpenSSL not available in NDK"};
}

std::optional<std::string> SpotifyAuth::getValidAccessToken() {
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();

    if (!config_.access_token.empty() && config_.token_expiry > now + 30000) {
        return config_.access_token;
    }

    return std::nullopt;
}

bool SpotifyAuth::isAuthenticated() const {
    return !config_.access_token.empty() && config_.access_token != "PENDING_TOKEN_EXCHANGE";
}

void SpotifyAuth::logout() {
    config_.access_token.clear();
    config_.refresh_token.clear();
    config_.token_expiry = 0;
    config_.pkce_verifier.clear();
    config_.pkce_challenge.clear();
    if (token_update_cb_) token_update_cb_(config_);
}

void SpotifyAuth::saveTokens(const std::string& access_token, const std::string& refresh_token, int expires_in) {
    config_.access_token = access_token;
    config_.refresh_token = refresh_token;
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
    config_.token_expiry = now + static_cast<int64_t>(expires_in) * 1000;

    if (token_update_cb_) token_update_cb_(config_);
}

} // namespace sky_lyrics