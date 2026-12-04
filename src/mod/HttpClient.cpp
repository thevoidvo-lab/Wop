#include "mod/HttpClient.h"

#include <httplib.h>

#include <thread>
#include <mutex>
#include <memory>

namespace sky_lyrics {

class HttpClient::Impl {
public:
    HttpResponse doRequest(const HttpRequest& req) {
        HttpResponse resp;
        resp.error.clear();

        std::string host;
        std::string path;
        int port = 80;
        bool is_https = false;

        if (!parseUrl(req.url, host, path, port, is_https)) {
            resp.error = "Invalid URL: " + req.url;
            resp.status_code = 0;
            return resp;
        }

        std::unique_ptr<httplib::Client> cli;
        if (is_https) {
            cli = std::make_unique<httplib::SSLClient>(host, port);
        } else {
            cli = std::make_unique<httplib::Client>(host, port);
        }

        cli->set_connection_timeout(
            static_cast<int>(req.timeout.count() / 1000),
            static_cast<int>((req.timeout.count() % 1000) * 1000)
        );
        cli->set_read_timeout(
            static_cast<int>(req.timeout.count() / 1000),
            static_cast<int>((req.timeout.count() % 1000) * 1000)
        );
        cli->set_write_timeout(
            static_cast<int>(req.timeout.count() / 1000),
            static_cast<int>((req.timeout.count() % 1000) * 1000)
        );

        cli->set_follow_location(req.follow_redirects);

        httplib::Headers headers;
        for (const auto& [k, v] : default_headers_) {
            headers.emplace(k, v);
        }
        for (const auto& [k, v] : req.headers) {
            headers.emplace(k, v);
        }

        httplib::Result result;
        if (req.method == "GET") {
            result = cli->Get(path.c_str(), headers);
        } else if (req.method == "POST") {
            result = cli->Post(path.c_str(), headers, req.body, "application/x-www-form-urlencoded");
        } else if (req.method == "PUT") {
            result = cli->Put(path.c_str(), headers, req.body, "application/json");
        } else if (req.method == "DELETE") {
            result = cli->Delete(path.c_str(), headers, req.body);
        } else {
            resp.error = "Unsupported HTTP method: " + req.method;
            resp.status_code = 0;
            return resp;
        }

        if (!result) {
            resp.error = "Request failed: error code " + std::to_string(static_cast<int>(result.error()));
            resp.status_code = 0;
            return resp;
        }

        resp.status_code = result->status;
        resp.body = result->body;
        for (const auto& [k, v] : result->headers) {
            resp.headers[k] = v;
        }

        return resp;
    }

    void setDefaultHeader(std::string_view key, std::string_view value) {
        default_headers_[std::string(key)] = std::string(value);
    }

    void clearDefaultHeaders() {
        default_headers_.clear();
    }

private:
    bool parseUrl(const std::string& url, std::string& host, std::string& path, int& port, bool& is_https) {
        size_t pos = 0;
        if (url.rfind("https://", 0) == 0) {
            is_https = true;
            pos = 8;
            port = 443;
        } else if (url.rfind("http://", 0) == 0) {
            is_https = false;
            pos = 7;
            port = 80;
        } else {
            return false;
        }

        size_t path_start = url.find('/', pos);
        if (path_start == std::string::npos) {
            host = url.substr(pos);
            path = "/";
        } else {
            std::string host_port = url.substr(pos, path_start - pos);
            path = url.substr(path_start);

            size_t colon = host_port.find(':');
            if (colon != std::string::npos) {
                host = host_port.substr(0, colon);
                try {
                    port = std::stoi(host_port.substr(colon + 1));
                } catch (...) {
                    return false;
                }
            } else {
                host = host_port;
            }
        }
        return true;
    }

    std::map<std::string, std::string> default_headers_;
    std::mutex mutex_;
};

HttpClient::HttpClient() : pImpl(std::make_unique<Impl>()) {}

HttpClient::~HttpClient() = default;

HttpClient::HttpClient(HttpClient&& other) noexcept : pImpl(std::move(other.pImpl)) {}

HttpClient& HttpClient::operator=(HttpClient&& other) noexcept {
    pImpl = std::move(other.pImpl);
    return *this;
}

HttpResponse HttpClient::get(std::string_view url, const std::map<std::string, std::string>& headers) {
    HttpRequest req;
    req.url = url;
    req.method = "GET";
    req.headers = headers;
    return request(req);
}

HttpResponse HttpClient::post(std::string_view url, std::string_view body, const std::map<std::string, std::string>& headers) {
    HttpRequest req;
    req.url = url;
    req.method = "POST";
    req.body = body;
    req.headers = headers;
    return request(req);
}

HttpResponse HttpClient::request(const HttpRequest& req) {
    return pImpl->doRequest(req);
}

void HttpClient::requestAsync(const HttpRequest& req, Callback callback) {
    std::thread([this, req, callback = std::move(callback)]() mutable {
        HttpResponse resp = pImpl->doRequest(req);
        callback(resp);
    }).detach();
}

void HttpClient::setDefaultHeader(std::string_view key, std::string_view value) {
    pImpl->setDefaultHeader(key, value);
}

void HttpClient::clearDefaultHeaders() {
    pImpl->clearDefaultHeaders();
}

std::string HttpClient::buildUrl(std::string_view base, const std::map<std::string, std::string>& params) {
    std::string url(base);
    bool first = url.find('?') == std::string::npos;
    for (const auto& [k, v] : params) {
        url += first ? "?" : "&";
        first = false;
        url += k + "=" + v;
    }
    return url;
}

std::optional<nlohmann::json> HttpClient::parseJson(const HttpResponse& resp) {
    if (!resp.success()) return std::nullopt;
    try {
        return nlohmann::json::parse(resp.body);
    } catch (...) {
        return std::nullopt;
    }
}

} // namespace sky_lyrics