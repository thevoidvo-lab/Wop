#pragma once

#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include <functional>

namespace sky_lyrics {

class TcpServer {
public:
    explicit TcpServer(int port);
    ~TcpServer();

    // Start listening on the port
    bool start();
    // Stop listening
    void stop();

    // Set callback for when data is received
    using DataCallback = std::function<void(const std::string&)>;
    void setDataCallback(DataCallback cb) { data_cb_ = std::move(cb); }

    bool isRunning() const { return running_; }

private:
    int port_;
    std::atomic<bool> running_{false};
    std::thread serverThread_;
    DataCallback data_cb_;

    void run();
    void handleClient(int clientSocket);
};

} // namespace sky_lyrics