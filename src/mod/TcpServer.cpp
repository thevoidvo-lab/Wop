#include "mod/TcpServer.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <android/log.h>
#include <cstdlib>

namespace sky_lyrics {

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SkyLyrics", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "SkyLyrics", __VA_ARGS__)

TcpServer::TcpServer(int port) : port_(port) {}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start() {
    if (running_) return true;

    running_ = true;
    serverThread_ = std::thread(&TcpServer::run, this);
    return true;
}

void TcpServer::stop() {
    running_ = false;
    if (serverThread_.joinable()) {
        serverThread_.join();
    }
}

void TcpServer::run() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        LOGE("Failed to create socket");
        running_ = false;
        return;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(port_));

    if (bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        LOGE("Failed to bind to port %d", port_);
        close(server_fd);
        running_ = false;
        return;
    }

    if (listen(server_fd, 5) < 0) {
        LOGE("Failed to listen on port %d", port_);
        close(server_fd);
        running_ = false;
        return;
    }

    LOGI("SkyLyrics TCP server listening on port %d", port_);

    // Set non-blocking so we can check running_ flag
    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    setsockopt(server_fd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));

    while (running_) {
        int client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd < 0) {
            continue; // Timeout or error, check running_
        }

        // Handle client in this thread (simple, one at a time)
        handleClient(client_fd);
        close(client_fd);
    }

    close(server_fd);
}

void TcpServer::handleClient(int client_fd) {
    char buffer[4096];
    std::string buffer_accum;

    while (running_) {
        ssize_t bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) break;

        buffer[bytes] = '\0';
        buffer_accum += buffer;

        // Process complete lines (JSON lines separated by newline)
        size_t pos;
        while ((pos = buffer_accum.find('\n')) != std::string::npos) {
            std::string line = buffer_accum.substr(0, pos);
            buffer_accum.erase(0, pos + 1);

            if (!line.empty() && data_cb_) {
                data_cb_(line);
            }
        }
    }
}

} // namespace sky_lyrics