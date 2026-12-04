#pragma once

#include <string>
#include <string_view>
#include <map>
#include <optional>
#include <functional>
#include <chrono>

#include <nlohmann/json.hpp>

namespace sky_lyrics {

struct HttpResponse {
    int status_code = 0;
    std::string body;
    std::map<std::string, std::string> headers;
    std::string error;
    bool success() const { return status_code >= 200 && status_code < 300 && error.empty(); }
};

struct HttpRequest {
    std::string url;
    std::string method = "GET";
    std::map<std::string, std::string> headers;
    std::string body;
    std::chrono::milliseconds timeout = std::chrono::seconds(10);
    bool follow_redirects = true;
    bool use_https = true;
};

class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    HttpClient(const HttpClient&) = delete;
    HttpClient& operator=(const HttpClient&) = delete;
    HttpClient(HttpClient&&) noexcept;
    HttpClient& operator=(HttpClient&&) noexcept;

    HttpResponse get(std::string_view url, const std::map<std::string, std::string>& headers = {});
    HttpResponse post(std::string_view url, std::string_view body, const std::map<std::string, std::string>& headers = {});
    HttpResponse request(const HttpRequest& req);

    using Callback = std::function<void(const HttpResponse&)>;
    void requestAsync(const HttpRequest& req, Callback callback);

    void setDefaultHeader(std::string_view key, std::string_view value);
    void clearDefaultHeaders();

    static std::string buildUrl(std::string_view base, const std::map<std::string, std::string>& params);
    static std::optional<nlohmann::json> parseJson(const HttpResponse& resp);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace sky_lyrics