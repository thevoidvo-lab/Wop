#pragma once

#include <jni.h>
#include <string>
#include <optional>
#include <chrono>
#include <functional>

#include "mod/Types.h"

namespace sky_lyrics {

class JniMediaSession {
public:
    explicit JniMediaSession(JavaVM* jvm);
    ~JniMediaSession();

    bool init(JNIEnv* env);

    std::optional<TrackInfo> getCurrentTrack();
    bool hasActiveSession() const;

private:
    JavaVM* jvm_ = nullptr;

    jclass media_session_manager_cls_ = nullptr;
    jclass media_controller_cls_ = nullptr;
    jclass media_metadata_cls_ = nullptr;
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

    jclass activity_thread_cls_ = nullptr;
    jmethodID mid_current_application_ = nullptr;
};

} // namespace sky_lyrics