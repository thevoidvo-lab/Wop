#include "mod/JniMediaSession.h"

#include <jni.h>
#include <android/log.h>
#include <chrono>
#include <cstring>

namespace sky_lyrics {

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SkyLyrics", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "SkyLyrics", __VA_ARGS__)

JniMediaSession::JniMediaSession(JavaVM* jvm) : jvm_(jvm) {}

JniMediaSession::~JniMediaSession() {
    JNIEnv* env = nullptr;
    if (jvm_->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        jvm_->AttachCurrentThread(&env, nullptr);
    }
    if (env && global_context_) {
        env->DeleteGlobalRef(global_context_);
    }
    if (env && media_session_cls_) {
        env->DeleteGlobalRef(media_session_cls_);
    }
    if (env && media_controller_cls_) {
        env->DeleteGlobalRef(media_controller_cls_);
    }
    if (env && metadata_cls_) {
        env->DeleteGlobalRef(metadata_cls_);
    }
    if (env && playback_state_cls_) {
        env->DeleteGlobalRef(playback_state_cls_);
    }
    if (env) {
        jvm_->DetachCurrentThread();
    }
}

bool JniMediaSession::init(JNIEnv* env) {
    // Get Context class and getSystemService method
    jclass context_cls = env->FindClass("android/content/Context");
    if (!context_cls) {
        LOGE("Failed to find Context class");
        return false;
    }
    mid_get_system_service_ = env->GetMethodID(context_cls, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    if (!mid_get_system_service_) {
        LOGE("Failed to find getSystemService method");
        return false;
    }
    env->DeleteLocalRef(context_cls);

    // Get MediaSessionManager class
    jclass media_session_manager_cls = env->FindClass("android/media/session/MediaSessionManager");
    if (!media_session_manager_cls) {
        LOGE("Failed to find MediaSessionManager class");
        return false;
    }
    mid_get_active_sessions_ = env->GetMethodID(media_session_manager_cls, "getActiveSessions", "(Landroid/component/name/ComponentName;)Ljava/util/List;");
    if (!mid_get_active_sessions_) {
        LOGE("Failed to find getActiveSessions method");
        return false;
    }
    env->DeleteLocalRef(media_session_manager_cls);

    // Get MediaController class
    media_controller_cls_ = (jclass)env->NewGlobalRef(env->FindClass("android/media/session/MediaController"));
    if (!media_controller_cls_) {
        LOGE("Failed to find MediaController class");
        return false;
    }
    mid_get_controller_ = env->GetMethodID(media_controller_cls_, "getController", "()Landroid/media/session/MediaController;");
    if (!mid_get_controller_) {
        LOGE("Failed to find getController method");
        return false;
    }
    mid_get_metadata_ = env->GetMethodID(media_controller_cls_, "getMetadata", "()Landroid/media/MediaMetadata;");
    if (!mid_get_metadata_) {
        LOGE("Failed to find getMetadata method");
        return false;
    }
    mid_get_playback_state_ = env->GetMethodID(media_controller_cls_, "getPlaybackState", "()Landroid/media/session/PlaybackState;");
    if (!mid_get_playback_state_) {
        LOGE("Failed to find getPlaybackState method");
        return false;
    }

    // Get MediaMetadata class
    metadata_cls_ = (jclass)env->NewGlobalRef(env->FindClass("android/media/MediaMetadata"));
    if (!metadata_cls_) {
        LOGE("Failed to find MediaMetadata class");
        return false;
    }
    mid_get_string_ = env->GetMethodID(metadata_cls_, "getString", "(Ljava/lang/String;)Ljava/lang/String;");
    if (!mid_get_string_) {
        LOGE("Failed to find getString method");
        return false;
    }

    // Get PlaybackState class
    playback_state_cls_ = (jclass)env->NewGlobalRef(env->FindClass("android/media/session/PlaybackState"));
    if (!playback_state_cls_) {
        LOGE("Failed to find PlaybackState class");
        return false;
    }
    mid_get_long_ = env->GetMethodID(playback_state_cls_, "getLongAttribute", "(Ljava/lang/String;J)J");
    if (!mid_get_long_) {
        LOGE("Failed to find getLongAttribute method");
        return false;
    }
    mid_get_boolean_ = env->GetMethodID(playback_state_cls_, "getBooleanAttribute", "(Ljava/lang/String;Z)Z");
    if (!mid_get_boolean_) {
        LOGE("Failed to find getBooleanAttribute method");
        return false;
    }

    // Create a global context reference (we need a Context to get system service)
    // For now, we'll try to get it from the main activity context later
    // This is a simplified approach - in practice we need a valid Context
    return true;
}

bool JniMediaSession::hasActiveSession() const {
    return true; // Will be checked in getCurrentTrack
}

std::optional<TrackInfo> JniMediaSession::getCurrentTrack() {
    JNIEnv* env = nullptr;
    jboolean attached = JNI_FALSE;
    if (jvm_->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        attached = jvm_->AttachCurrentThread(&env, nullptr);
        if (attached != JNI_OK) {
            LOGE("Failed to attach current thread");
            return std::nullopt;
        }
    }

    // We need a Context to get MediaSessionManager
    // Try to get it from the app context
    // For this to work, we need to store a valid Context reference
    // This is a simplified implementation
    jclass context_cls = env->FindClass("android/content/Context");
    if (!context_cls) {
        LOGE("Context class not found");
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    jfieldID fid_context = env->GetStaticFieldID(context_cls, "MEDIA_SESSION_SERVICE", "Ljava/lang/String;");
    if (!fid_context) {
        LOGE("MEDIA_SESSION_SERVICE field not found");
        env->DeleteLocalRef(context_cls);
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }
    jstring service_name = (jstring)env->GetStaticObjectField(context_cls, fid_context);
    env->DeleteLocalRef(context_cls);

    // Try to get context from the main activity via Class.forName
    jclass activity_thread_cls = env->FindClass("android/app/ActivityThread");
    if (!activity_thread_cls) {
        LOGE("ActivityThread class not found");
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }
    jmethodID mid_current_application = env->GetStaticMethodID(activity_thread_cls, "currentApplication", "()Landroid/app/Application;");
    if (!mid_current_application) {
        LOGE("currentApplication method not found");
        env->DeleteLocalRef(activity_thread_cls);
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }
    jobject application = env->CallStaticObjectMethod(activity_thread_cls, mid_current_application);
    env->DeleteLocalRef(activity_thread_cls);

    if (!application) {
        LOGE("Application is null");
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    // Get MediaSessionManager from application context
    jobject media_session_manager = env->CallObjectMethod(application, mid_get_system_service_, service_name);
    env->DeleteLocalRef(service_name);
    env->DeleteLocalRef(application);

    if (!media_session_manager) {
        LOGE("MediaSessionManager is null");
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    // Get active sessions (pass null for filter)
    jobject active_sessions = env->CallObjectMethod(media_session_manager, mid_get_active_sessions_, nullptr);
    env->DeleteLocalRef(media_session_manager);

    if (!active_sessions) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    jclass list_cls = env->FindClass("java/util/List");
    if (!list_cls) {
        env->DeleteLocalRef(active_sessions);
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }
    jmethodID mid_size = env->GetMethodID(list_cls, "size", "()I");
    jmethodID mid_get = env->GetMethodID(list_cls, "get", "(I)Ljava/lang/Object;");

    jint size = env->CallIntMethod(active_sessions, mid_size);
    if (size <= 0) {
        env->DeleteLocalRef(active_sessions);
        env->DeleteLocalRef(list_cls);
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    // Get the first active session (most recent)
    jobject token = env->CallObjectMethod(active_sessions, mid_get, 0);
    env->DeleteLocalRef(active_sessions);
    env->DeleteLocalRef(list_cls);

    if (!token) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    // Create MediaController from the session token
    jmethodID mid_ctor = env->GetMethodID(media_controller_cls_, "<init>", "(Landroid/content/Context;Landroid/os/IBinder;)V");
    if (!mid_ctor) {
        LOGE("MediaController constructor not found");
        env->DeleteLocalRef(token);
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    jobject controller = env->NewObject(media_controller_cls_, mid_ctor, application, token);
    env->DeleteLocalRef(token);
    env->DeleteLocalRef(application);

    if (!controller) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    // Get metadata
    jobject metadata = env->CallObjectMethod(controller, mid_get_metadata_);
    jobject playback_state = env->CallObjectMethod(controller, mid_get_playback_state_);
    env->DeleteLocalRef(controller);

    TrackInfo track;

    if (metadata) {
        // Get title
        jstring title_str = (jstring)env->CallObjectMethod(metadata, mid_get_string_, env->NewStringUTF("android.media.metadata.TITLE"));
        if (title_str) {
            const char* title_chars = env->GetStringUTFChars(title_str, nullptr);
            track.title = title_chars;
            env->ReleaseStringUTFChars(title_str, title_chars);
            env->DeleteLocalRef(title_str);
        }

        // Get artist
        jstring artist_str = (jstring)env->CallObjectMethod(metadata, mid_get_string_, env->NewStringUTF("android.media.metadata.ARTIST"));
        if (artist_str) {
            const char* artist_chars = env->GetStringUTFChars(artist_str, nullptr);
            track.artist = artist_chars;
            env->ReleaseStringUTFChars(artist_str, artist_chars);
            env->DeleteLocalRef(artist_str);
        }

        // Get album
        jstring album_str = (jstring)env->CallObjectMethod(metadata, mid_get_string_, env->NewStringUTF("android.media.metadata.ALBUM"));
        if (album_str) {
            const char* album_chars = env->GetStringUTFChars(album_str, nullptr);
            track.album = album_chars;
            env->ReleaseStringUTFChars(album_str, album_chars);
            env->DeleteLocalRef(album_str);
        }

        // Get duration
        jstring duration_key = env->NewStringUTF("android.media.metadata.DURATION");
        jlong duration = env->CallLongMethod(metadata, mid_get_long_, duration_key, 0);
        track.duration_ms = static_cast<int64_t>(duration);
        env->DeleteLocalRef(duration_key);

        env->DeleteLocalRef(metadata);
    }

    if (playback_state) {
        jstring state_key = env->NewStringUTF("android.media.session.PlaybackState.STATE");
        jlong state = env->CallLongMethod(playback_state, mid_get_long_, state_key, 0);
        env->DeleteLocalRef(state_key);

        // STATE_PLAYING = 3
        track.is_playing = (state == 3);

        jstring pos_key = env->NewStringUTF("android.media.session.PlaybackState.POSITION");
        jlong position = env->CallLongMethod(playback_state, mid_get_long_, pos_key, 0);
        track.progress_ms = static_cast<int64_t>(position);
        env->DeleteLocalRef(pos_key);

        env->DeleteLocalRef(playback_state);
    }

    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
    track.update_time_ms = now;

    if (attached == JNI_TRUE) {
        jvm_->DetachCurrentThread();
    }

    // Only return if we have at least title or artist
    if (track.title.empty() && track.artist.empty()) {
        return std::nullopt;
    }

    return track;
}

} // namespace sky_lyrics