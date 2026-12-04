#pragma once

#include <jni.h>
#include <string>
#include <optional>
#include <chrono>
#include <functional>

namespace sky_lyrics {

struct TrackInfo {
    std::string title;
    std::string artist;
    std::string album;
    int64_t duration_ms = 0;
    int64_t progress_ms = 0;
    bool is_playing = false;
    int64_t update_time_ms = 0;
};

class JniMediaSession {
public:
    explicit JniMediaSession(JavaVM* jvm);
    ~JniMediaSession();

    // Initialize JNI (call once on load)
    bool init(JNIEnv* env);

    // Get current track info from Android MediaSession
    // Returns std::nullopt if no media session is active
    std::optional<TrackInfo> getCurrentTrack();

    // Check if media session is available
    bool hasActiveSession() const;

private:
    JavaVM* jvm_ = nullptr;
    jclass media_session_cls_ = nullptr;
    jclass media_controller_cls_ = nullptr;
    jclass metadata_cls_ = nullptr;
    jclass playback_state_cls_ = nullptr;

    jmethodID mid_get_system_service_ = nullptr;
    jmethodID mid_get_active_sessions_ = nullptr;
    jmethodID mid_get_controller_ = nullptr;
    jmethodID mid_get_metadata_ = nullptr;
    jmethodID mid_get_playback_state_ = nullptr;
    jmethodID mid_get_string_ = nullptr;
    jmethodID mid_get_long_ = nullptr;
    jmethodID mid_get_boolean_ = nullptr;

    jobject global_context_ = nullptr;

    // Helper to call JNI methods safely
    template<typename T>
    T callJniMethod(JNIEnv* env, jobject obj, jmethodID method, ...);
};

} // namespace sky_lyrics