#include "mod/LyricsOverlay.h"

#include <android/log.h>
#include <algorithm>
#include <cmath>

namespace sky_lyrics {

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SkyLyrics", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "SkyLyrics", __VA_ARGS__)
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, "SkyLyrics", __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, "SkyLyrics", __VA_ARGS__)

LyricsOverlay::LyricsOverlay(const LyricsDisplayConfig& display_config)
    : display_config_(display_config),
      last_render_time_(std::chrono::steady_clock::now()) {}

LyricsOverlay::~LyricsOverlay() {
    shutdown();
}

bool LyricsOverlay::init(JNIEnv* env) {
    jvm_ = env->GetJavaVM();
    render_3d_ = display_config_.render_3d;

    if (render_3d_) {
        LOGI("3D render mode enabled - attempting world-space lyrics");
        LOGW("3D sky rendering is experimental - may not work on all MCBE versions");
    }

    return true;
}

void LyricsOverlay::shutdown() {
    render_3d_ = false;
    jvm_ = nullptr;
}

void LyricsOverlay::setLyrics(const LyricsResult& result) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    current_lyrics_ = result;
    current_line_ = -1;
    layout_lines_.clear();
}

void LyricsOverlay::updateProgress(int64_t progress_ms, bool is_playing) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    current_progress_ms_ = progress_ms;
    is_playing_ = is_playing;

    if (is_playing && current_lyrics_.is_synced && !current_lyrics_.lines.empty()) {
        int new_line = -1;
        for (size_t i = 0; i < current_lyrics_.lines.size(); ++i) {
            if (current_lyrics_.lines[i].timestamp_ms <= current_progress_ms_) {
                new_line = static_cast<int>(i);
            } else {
                break;
            }
        }

        if (new_line != current_line_) {
            current_line_ = new_line;
            target_scroll_offset_ = -current_line_ * measureTextHeight(display_config_.scale);
        }
    }
}

void LyricsOverlay::updateConfig(const LyricsDisplayConfig& config) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    bool was_3d = display_config_.render_3d;
    display_config_ = config;
    render_3d_ = config.render_3d;
    layout_lines_.clear();

    if (render_3d_ && !was_3d) {
        LOGI("3D render mode enabled");
    }
}

float LyricsOverlay::measureTextHeight(float scale) const {
    return 14.0f * scale;
}

void LyricsOverlay::layoutLines(float screen_width, float screen_height) {
    layout_lines_.clear();

    if (current_lyrics_.lines.empty()) return;

    float line_height = measureTextHeight(display_config_.scale);
    float center_y = screen_height * display_config_.y_position;

    int start = 0;
    int end = static_cast<int>(current_lyrics_.lines.size());

    if (current_line_ >= 0) {
        start = std::max(0, current_line_ - display_config_.fade_distance);
        end = std::min(static_cast<int>(current_lyrics_.lines.size()),
                       current_line_ + display_config_.max_lines + display_config_.fade_distance);
    } else {
        end = std::min(end, display_config_.max_lines);
    }

    for (int i = start; i < end; ++i) {
        const auto& lyric = current_lyrics_.lines[i];
        LyricLine tl;
        tl.text = lyric.text;
        tl.translation = lyric.translation;
        tl.is_current = (i == current_line_);

        if (tl.is_current) {
            tl.alpha = 1.0f;
        } else {
            int dist = std::abs(i - current_line_);
            if (dist <= display_config_.fade_distance) {
                tl.alpha = 1.0f - (static_cast<float>(dist) / (display_config_.fade_distance + 1)) * 0.7f;
            } else {
                tl.alpha = 0.3f;
            }
        }

        float y_offset = (i - current_line_) * line_height + scroll_offset_;
        tl.y = center_y + y_offset;
        tl.height = line_height;

        layout_lines_.push_back(tl);
    }
}

void LyricsOverlay::onRenderTick(float tick_delta) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    if (!display_config_.enabled) return;
    if (current_lyrics_.lines.empty()) return;

    auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - last_render_time_).count();
    last_render_time_ = now;

    // Smooth scroll
    if (display_config_.scroll_animation) {
        float diff = target_scroll_offset_ - scroll_offset_;
        scroll_offset_ += diff * std::min(1.0f, dt / display_config_.scroll_speed);
    } else {
        scroll_offset_ = target_scroll_offset_;
    }

    if (render_3d_) {
        render3D(tick_delta);
    }
    // 2D overlay rendering would be done via JNI callback to Java
    // For now, the overlay data is updated and ready for Java side to render
}

void LyricsOverlay::render3D(float tick_delta) {
    // 3D world rendering - attempting to render lyrics in Minecraft world space
    // This requires access to Minecraft's render pipeline (Tessellator, BufferBuilder, FontRenderer)
    // which are version-specific and not exposed by Preloader SDK
    
    LOGD("3D render tick - experimental");
}

} // namespace sky_lyrics