#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace artkit {

struct ExportConfig {
    std::string output = "export/animation.mp4";
    int width = 1920;
    int height = 1080;
    int fps = 60;
    double duration = 20.0;
    bool keepFrames = false;
    int crf = 16;
};

class Recorder {
public:
    bool begin(const ExportConfig& config);

    // Reads back the currently bound framebuffer (RGBA8) and writes frame_XXXXX.png.
    bool capture(int frameIndex);

    bool finish();

    int frameCount() const;
    const std::filesystem::path& frameDirectory() const { return m_framesDir; }
    const std::filesystem::path& videoPathRef() const { return m_videoPath; }
    const std::filesystem::path& videoPath() const { return m_videoPath; }

private:
    ExportConfig m_config;
    std::filesystem::path m_framesDir;
    std::filesystem::path m_videoPath;
    std::vector<unsigned char> m_pixels;
    std::vector<unsigned char> m_flipped;
};

// Reads the currently bound framebuffer (RGBA8) and writes it to `path` as a top-down PNG.
bool saveScreenshotPng(int width, int height, const std::string& path);

} // namespace artkit
