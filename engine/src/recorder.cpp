#include "artkit/recorder.hpp"

#include "artkit/gl.hpp"
#include "artkit/log.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>

#include <stb_image_write.h>

namespace artkit {

bool Recorder::begin(const ExportConfig& config) {
    m_config = config;

    std::filesystem::path output(config.output);
    const bool isVideo = output.extension() == ".mp4";

    std::filesystem::path root;
    if (isVideo) {
        m_videoPath = output;
        root = output.parent_path();
    } else {
        m_videoPath.clear();
        root = output;
    }
    if (root.empty()) {
        root = ".";
    }

    std::error_code ec;
    std::filesystem::create_directories(root, ec);

    m_framesDir = root / "frames";
    std::filesystem::remove_all(m_framesDir, ec);
    std::filesystem::create_directories(m_framesDir, ec);
    if (ec) {
        logError("cannot create export directory: " + m_framesDir.string());
        return false;
    }

    const auto pixelCount = static_cast<std::size_t>(m_config.width) * static_cast<std::size_t>(m_config.height) * 4u;
    m_pixels.resize(pixelCount);
    m_flipped.resize(pixelCount);

    logInfo("export frames -> " + m_framesDir.string());
    return true;
}

bool Recorder::capture(int frameIndex) {
    if (m_pixels.empty()) {
        return false;
    }

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, m_config.width, m_config.height, GL_RGBA, GL_UNSIGNED_BYTE, m_pixels.data());

    const auto rowBytes = static_cast<std::size_t>(m_config.width) * 4u;
    for (int y = 0; y < m_config.height; ++y) {
        const std::size_t source = static_cast<std::size_t>(m_config.height - 1 - y) * rowBytes;
        const std::size_t destination = static_cast<std::size_t>(y) * rowBytes;
        std::memcpy(m_flipped.data() + destination, m_pixels.data() + source, rowBytes);
    }

    char name[64] = {};
    std::snprintf(name, sizeof(name), "frame_%05d.png", frameIndex);
    const std::filesystem::path path = m_framesDir / name;

    const int written = stbi_write_png(path.string().c_str(),
                                       m_config.width,
                                       m_config.height,
                                       4,
                                       m_flipped.data(),
                                       static_cast<int>(rowBytes));
    if (written == 0) {
        logError("failed to write " + path.string());
        return false;
    }
    return true;
}

bool Recorder::finish() {
    if (m_videoPath.empty()) {
        logInfo("frames written to " + m_framesDir.string());
        return true;
    }

    std::error_code ec;
    const std::filesystem::path absoluteFrames = std::filesystem::absolute(m_framesDir, ec);
    const std::filesystem::path absoluteVideo = std::filesystem::absolute(m_videoPath, ec);

    const std::string pattern = (absoluteFrames / "frame_%05d.png").string();
    const std::string command =
        "ffmpeg -y -hide_banner -loglevel error"
        " -framerate " + std::to_string(m_config.fps) +
        " -i \"" + pattern + "\""
        " -c:v libx264 -preset slow -crf " + std::to_string(m_config.crf) +
        " -pix_fmt yuv420p -movflags +faststart"
        " \"" + absoluteVideo.string() + "\"";

    logInfo("encoding: " + command);
    const int result = std::system(command.c_str());
    if (result != 0) {
        logError("ffmpeg failed (exit code " + std::to_string(result) + "). Are the PNG frames still available?");
        return false;
    }

    logInfo("video written to " + absoluteVideo.string());
    if (!m_config.keepFrames) {
        std::filesystem::remove_all(m_framesDir, ec);
    }
    return true;
}

int Recorder::frameCount() const {
    const double frames = m_config.duration * static_cast<double>(m_config.fps);
    return static_cast<int>(frames + 0.5);
}

bool saveScreenshotPng(int width, int height, const std::string& path) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    const auto rowBytes = static_cast<std::size_t>(width) * 4u;
    std::vector<unsigned char> pixels(rowBytes * static_cast<std::size_t>(height));
    std::vector<unsigned char> flipped(pixels.size());

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    for (int y = 0; y < height; ++y) {
        const std::size_t source = static_cast<std::size_t>(height - 1 - y) * rowBytes;
        const std::size_t destination = static_cast<std::size_t>(y) * rowBytes;
        std::memcpy(flipped.data() + destination, pixels.data() + source, rowBytes);
    }

    const int written = stbi_write_png(path.c_str(), width, height, 4, flipped.data(), static_cast<int>(rowBytes));
    if (written == 0) {
        logError("failed to write screenshot " + path);
        return false;
    }
    logInfo("screenshot written to " + path);
    return true;
}

} // namespace artkit
