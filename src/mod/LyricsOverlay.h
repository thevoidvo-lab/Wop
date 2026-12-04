#pragma once

#include <string>
#include <vector>
#include <mutex>
#include <chrono>

#include "mod/Config.h"
#include "mod/LyricsFetcher.h"

namespace sky_lyrics {

class LyricsOverlay {
public:
    explicit LyricsOverlay(const LyricsDisplayConfig& display_config);
    ~LyricsOverlay();

    // Called from mod enable - attempts to init 3D render
    bool init(JNIEnv* env);
    // Called from mod disable
    void shutdown();

    // Called from Java JNI when MediaSession track changes
    void setLyrics(const LyricsResult& result);
    // Called periodically to update playback progress
    void updateProgress(int64_t progress_ms, bool is_playing);
    // Called when config changes
    void updateConfig(const LyricsDisplayConfig& config);

    // Called every render tick from JNI
    void onRenderTick(float tick_delta);

    // Get current line for external use
    int getCurrentLineIndex() const { return current_line_; }
    const std::vector<LyricLine>& getLines() const { return layout_lines_; }

    bool is3DRendering() const { return render_3d_; }

private:
    mutable std::mutex data_mutex_;
    LyricsDisplayConfig display_config_;
    LyricsResult current_lyrics_;
    int64_t current_progress_ms_ = 0;
    bool is_playing_ = false;
    std::vector<LyricLine> layout_lines_;
    int current_line_ = -1;
    float scroll_offset_ = 0.0f;
    float target_scroll_offset_ = 0.0f;
    std::chrono::steady_clock::time_point last_render_time_;

    // 3D world rendering
    bool render_3d_ = false;
    JavaVM* jvm_ = nullptr;

    float measureTextHeight(float scale) const;
    void layoutLines(float screen_width, float screen_height);
    void render3D(float tick_delta);
    void render2D(float screen_width, float screen_height);
    bool tryHookRender(JNIEnv* env);
};

} // namespace sky_lyrics