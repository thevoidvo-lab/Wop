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
    if (env && media_session_manager_cls_) {
        env->DeleteGlobalRef(media_session_manager_cls_);
    }
    if (env && media_controller_cls_) {
        env->DeleteGlobalRef(media_controller_cls_);
    }
    if (env && media_metadata_cls_) {
        env->DeleteGlobalRef(media_metadata_cls_);
    }
    if (env && playback_state_cls_) {
        env->DeleteGlobalRef(playback_state_cls_);
    }
    if (env && activity_thread_cls_) {
        env->DeleteGlobalRef(activity_thread_cls_);
    }
    if (env) {
        jvm_->DetachCurrentThread();
    }
}

bool JniMediaSession::init(JNIEnv* env) {
    jvm_ = nullptr;
    if (env->GetJavaVM(&jvm_) != JNI_OK) {
        return false;
    }

    // Get Context class
    jclass context_cls = env->FindClass("android/content/Context");
    if (!context_cls) return false;
    mid_get_system_service_ = env->GetMethodID(context_cls, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    env->DeleteLocalRef(context_cls);
    if (!mid_get_system_service_) return false;

    // Get ActivityThread class
    jclass activity_thread_cls = env->FindClass("android/app/ActivityThread");
    if (!activity_thread_cls) return false;
    activity_thread_cls_ = (jclass)env->NewGlobalRef(activity_thread_cls);
    mid_current_application_ = env->GetStaticMethodID(activity_thread_cls, "currentApplication", "()Landroid/app/Application;");
    env->DeleteLocalRef(activity_thread_cls);
    if (!mid_current_application_) return false;

    // Get MediaSessionManager
    jclass media_session_manager_cls = env->FindClass("android/media/session/MediaSessionManager");
    if (!media_session_manager_cls) return false;
    media_session_manager_cls_ = (jclass)env->NewGlobalRef(media_session_manager_cls);
    mid_get_active_sessions_ = env->GetMethodID(media_session_manager_cls_, "getActiveSessions", "(Landroid/component/name/ComponentName;)Ljava/util/List;");
    env->DeleteLocalRef(media_session_manager_cls);
    if (!mid_get_active_sessions_) return false;

    // Get MediaController class
    media_controller_cls_ = (jclass)env->NewGlobalRef(env->FindClass("android/media/session/MediaController"));
    if (!media_controller_cls_) return false;
    mid_get_controller_ = env->GetMethodID(media_controller_cls_, "getController", "()Landroid/media/session/MediaController;");
    mid_get_metadata_ = env->GetMethodID(media_controller_cls_, "getMetadata", "()Landroid/media/MediaMetadata;");
    mid_get_playback_state_ = env->GetMethodID(media_controller_cls_, "getPlaybackState", "()Landroid/media/session/PlaybackState;");
    if (!mid_get_controller_ || !mid_get_metadata_ || !mid_get_playback_state_) return false;

    // Get MediaMetadata class
    media_metadata_cls_ = (jclass)env->NewGlobalRef(env->FindClass("android/media/MediaMetadata"));
    if (!media_metadata_cls_) return false;
    mid_get_string_ = env->GetMethodID(media_metadata_cls_, "getString", "(Ljava/lang/String;)Ljava/lang/String;");
    if (!mid_get_string_) return false;

    // Get PlaybackState class
    playback_state_cls_ = (jclass)env->NewGlobalRef(env->FindClass("android/media/session/PlaybackState"));
    if (!playback_state_cls_) return false;
    mid_get_long_ = env->GetMethodID(playback_state_cls_, "getLongAttribute", "(Ljava/lang/String;J)J");
    mid_get_boolean_ = env->GetMethodID(playback_state_cls_, "getBooleanAttribute", "(Ljava/lang/String;Z)Z");
    if (!mid_get_long_ || !mid_get_boolean_) return false;

    return true;
}

bool JniMediaSession::hasActiveSession() const {
    return global_context_ != nullptr;
}

std::optional<TrackInfo> JniMediaSession::getCurrentTrack() {
    JNIEnv* env = nullptr;
    jboolean attached = JNI_FALSE;
    if (jvm_->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        attached = jvm_->AttachCurrentThread(&env, nullptr);
        if (attached != JNI_OK) return std::nullopt;
    }

    // Get Application context
    jclass activity_thread_cls = env->FindClass("android/app/ActivityThread");
    if (!activity_thread_cls) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }
    jmethodID mid_current_application = env->GetStaticMethodID(activity_thread_cls, "currentApplication", "()Landroid/app/Application;");
    jobject application = env->CallStaticObjectMethod(activity_thread_cls, mid_current_application);
    env->DeleteLocalRef(activity_thread_cls);
    if (!application) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    // Get MediaSessionManager
    jobject media_session_manager = env->CallObjectMethod(application, mid_get_system_service_, env->NewStringUTF("media_session"));
    env->DeleteLocalRef(application);
    if (!media_session_manager) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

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
    env->DeleteLocalRef(active_sessions);
    env->DeleteLocalRef(list_cls);

    if (size <= 0) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    jobject token = env->CallObjectMethod(active_sessions, mid_get, 0);
    env->DeleteLocalRef(token);
    if (!token) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    jmethodID mid_ctor = env->GetMethodID(media_controller_cls_, "<init>", "(Landroid/content/Context;Landroid/os/IBinder;)V");
    if (!mid_ctor) {
        env->DeleteLocalRef(token);
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    jclass activity_thread_cls2 = env->FindClass("android/app/ActivityThread");
    jobject application2 = env->CallStaticObjectMethod(activity_thread_cls2, mid_current_application_);
    env->DeleteLocalRef(activity_thread_cls2);

    jobject controller = env->NewObject(media_controller_cls_, mid_ctor, application2, token);
    env->DeleteLocalRef(token);
    env->DeleteLocalRef(application2);
    if (!controller) {
        if (attached == JNI_TRUE) jvm_->DetachCurrentThread();
        return std::nullopt;
    }

    jobject metadata = env->CallObjectMethod(controller, mid_get_metadata_);
    jobject playback_state = env->CallObjectMethod(controller, mid_get_playback_state_);
    env->DeleteLocalRef(controller);

    TrackInfo track;

    if (metadata) {
        jstring title_str = (jstring)env->CallObjectMethod(metadata, mid_get_string_, env->NewStringUTF("android.media.metadata.TITLE"));
        if (title_str) {
            const char* title_chars = env->GetStringUTFChars(title_str, nullptr);
            track.title = title_chars;
            env->ReleaseStringUTFChars(title_str, title_chars);
            env->DeleteLocalRef(title_str);
        }
        jstring artist_str = (jstring)env->CallObjectMethod(metadata, mid_get_string_, env->NewStringUTF("android.media.metadata.ARTIST"));
        if (artist_str) {
            const char* artist_chars = env->GetStringUTFChars(artist_str, nullptr);
            track.artist = artist_chars;
            env->ReleaseStringUTFChars(artist_str, artist_chars);
            env->DeleteLocalRef(artist_str);
        }
        jstring album_str = (jstring)env->CallObjectMethod(metadata, mid_get_string_, env->NewStringUTF("android.media.metadata.ALBUM"));
        if (album_str) {
            const char* album_chars = env->GetStringUTFChars(album_str, nullptr);
            track.album = album_chars;
            env->ReleaseStringUTFChars(album_str, album_chars);
            env->DeleteLocalRef(album_str);
        }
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
        track.is_playing = (state == 3);
        jstring pos_key = env->NewStringUTF("android.media.session.PlaybackState.POSITION");
        jlong position = env->CallLongMethod(playback_state, mid_get_long_, pos_key, 0);
        track.progress_ms = static_cast<int64_t>(position);
        env->DeleteLocalRef(pos_key);
        env->DeleteLocalRef(playback_state);
    }

    if (attached == JNI_TRUE) jvm_->DetachCurrentThread();

    if (track.title.empty() && track.artist.empty()) {
        return std::nullopt;
    }
    return track;
}

} // namespace sky_lyrics