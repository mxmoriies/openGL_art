#include "lycoris.hpp"

#include "artkit/application.hpp"
#include "artkit/framebuffer.hpp"
#include "artkit/log.hpp"
#include "artkit/points.hpp"
#include "artkit/post.hpp"
#include "artkit/recorder.hpp"
#include "artkit/shader.hpp"
#include "artkit/timeline.hpp"

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <imgui.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#ifndef ARTKIT_SHADER_DIR
#define ARTKIT_SHADER_DIR "shaders"
#endif

#ifndef ARTKIT_APP_DIR
#define ARTKIT_APP_DIR "."
#endif

namespace {

struct Options {
    bool exportMode = false;
    bool smoke = false;
    std::string output;
    int width = 1920;
    int height = 1080;
    int fps = 60;
    double duration = 20.0;
    bool keepFrames = false;
    std::vector<double> times; // optional explicit timestamps, frames only
};

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        auto nextValue = [&](const char* fallback) -> std::string {
            if (i + 1 < argc) {
                return argv[++i];
            }
            return fallback;
        };

        if (argument == "--export" || argument == "--out") {
            options.exportMode = true;
            options.output = nextValue("export/animation_01.mp4");
        } else if (argument == "--smoke") {
            options.smoke = true;
            options.exportMode = true;
            if (options.output.empty()) {
                options.output = "build/smoke";
            }
        } else if (argument == "--width") {
            options.width = std::max(2, std::atoi(nextValue("1920").c_str()));
        } else if (argument == "--height") {
            options.height = std::max(2, std::atoi(nextValue("1080").c_str()));
        } else if (argument == "--fps") {
            options.fps = std::clamp(std::atoi(nextValue("60").c_str()), 1, 240);
        } else if (argument == "--duration") {
            options.duration = std::max(0.1, std::atof(nextValue("20").c_str()));
        } else if (argument == "--keep-frames") {
            options.keepFrames = true;
        } else if (argument == "--times") {
            options.exportMode = true;
            const std::string list = nextValue("");
            std::size_t start = 0;
            while (start <= list.size()) {
                const std::size_t comma = list.find(',', start);
                const std::string item = list.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
                if (!item.empty()) {
                    options.times.push_back(std::atof(item.c_str()));
                }
                if (comma == std::string::npos) {
                    break;
                }
                start = comma + 1;
            }
        }
    }
    if (options.output.empty()) {
        options.output = options.smoke ? "build/smoke" : "export/animation_01.mp4";
    }
    return options;
}

struct Settings {
    int quality = 520;

    float petalWidth = 0.095f;
    float cup = 0.05f;

    float pointSize = 2.1f;
    float alpha = 0.34f;

    glm::vec3 white{1.00f, 0.94f, 0.88f};
    glm::vec3 red{0.62f, 0.02f, 0.04f};
    glm::vec3 tip{1.00f, 0.14f, 0.18f};
    glm::vec3 anther{1.00f, 0.72f, 0.22f};
    float colorBoost = 1.0f;

    float wind = 0.05f;
    float windFrequency = 0.7f;

    float distance = 3.45f;
    float fov = 32.0f;
    float drift = 0.03f;
    float focus = 3.45f;
    float dof = 0.5f;

    float exposure = 1.0f;
    float bloom = 0.9f;
    float bloomThreshold = 0.8f;
    float grain = 0.03f;
    float vignette = 0.4f;

    double duration = 20.0;
};

nlohmann::json packed(const glm::vec3& value) {
    return nlohmann::json::array({value.r, value.g, value.b});
}

glm::vec3 unpacked(const nlohmann::json& value, const glm::vec3& fallback) {
    if (value.is_array() && value.size() == 3) {
        return glm::vec3(value[0].get<float>(), value[1].get<float>(), value[2].get<float>());
    }
    return fallback;
}

nlohmann::json settingsToJson(const Settings& settings) {
    nlohmann::json json;
    json["quality"] = settings.quality;
    json["petalWidth"] = settings.petalWidth;
    json["cup"] = settings.cup;
    json["pointSize"] = settings.pointSize;
    json["alpha"] = settings.alpha;
    json["white"] = packed(settings.white);
    json["red"] = packed(settings.red);
    json["tip"] = packed(settings.tip);
    json["anther"] = packed(settings.anther);
    json["colorBoost"] = settings.colorBoost;
    json["wind"] = settings.wind;
    json["windFrequency"] = settings.windFrequency;
    json["distance"] = settings.distance;
    json["fov"] = settings.fov;
    json["drift"] = settings.drift;
    json["focus"] = settings.focus;
    json["dof"] = settings.dof;
    json["exposure"] = settings.exposure;
    json["bloom"] = settings.bloom;
    json["bloomThreshold"] = settings.bloomThreshold;
    json["grain"] = settings.grain;
    json["vignette"] = settings.vignette;
    json["duration"] = settings.duration;
    return json;
}

void settingsFromJson(const nlohmann::json& json, Settings& settings) {
    settings.quality = json.value("quality", settings.quality);
    settings.petalWidth = json.value("petalWidth", settings.petalWidth);
    settings.cup = json.value("cup", settings.cup);
    settings.pointSize = json.value("pointSize", settings.pointSize);
    settings.alpha = json.value("alpha", settings.alpha);
    if (json.contains("white")) settings.white = unpacked(json["white"], settings.white);
    if (json.contains("red")) settings.red = unpacked(json["red"], settings.red);
    if (json.contains("tip")) settings.tip = unpacked(json["tip"], settings.tip);
    if (json.contains("anther")) settings.anther = unpacked(json["anther"], settings.anther);
    settings.colorBoost = json.value("colorBoost", settings.colorBoost);
    settings.wind = json.value("wind", settings.wind);
    settings.windFrequency = json.value("windFrequency", settings.windFrequency);
    settings.distance = json.value("distance", settings.distance);
    settings.fov = json.value("fov", settings.fov);
    settings.drift = json.value("drift", settings.drift);
    settings.focus = json.value("focus", settings.focus);
    settings.dof = json.value("dof", settings.dof);
    settings.exposure = json.value("exposure", settings.exposure);
    settings.bloom = json.value("bloom", settings.bloom);
    settings.bloomThreshold = json.value("bloomThreshold", settings.bloomThreshold);
    settings.grain = json.value("grain", settings.grain);
    settings.vignette = json.value("vignette", settings.vignette);
    settings.duration = json.value("duration", settings.duration);
}

float smoothstep01(float edge0, float edge1, float x) {
    const float t = glm::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

class LycorisApp {
public:
    LycorisApp(const artkit::AppConfig& config, std::string shaderDir)
        : m_app(config), m_shaderDir(std::move(shaderDir)), m_timeline(20.0, true, true) {}

    bool initialize() {
        m_layout = lycoris::defaultLayout();
        m_shape = lycoris::defaultShape();
        loadParams();

        const std::string vertexPath = m_shaderDir + "/lycoris.vert";
        const std::string fragmentPath = m_shaderDir + "/lycoris.frag";
        if (!m_shader.loadFiles(vertexPath, fragmentPath, "lycoris")) {
            artkit::logError("shader failed to load, see above");
        }
        m_timeline.setDuration(m_settings.duration);
        rebuildIfNeeded();
        return true;
    }

    int runInteractive() {
        m_app.initImGui();

        double previous = m_app.elapsed();
        while (!m_app.shouldClose()) {
            m_app.pollEvents();

            const double now = m_app.elapsed();
            double delta = now - previous;
            previous = now;
            delta = std::min(delta, 0.25);

            if (m_app.keyPressed(GLFW_KEY_ESCAPE)) m_app.requestClose();
            if (m_app.keyPressed(GLFW_KEY_SPACE)) m_timeline.playing = !m_timeline.playing;
            if (m_app.keyPressed(GLFW_KEY_R)) m_timeline.reset();
            if (m_app.keyPressed(GLFW_KEY_H)) m_showUi = !m_showUi;
            if (m_app.keyPressed(GLFW_KEY_F12)) m_wantScreenshot = true;

            m_timeline.update(delta);
            m_shader.pollHotReload(delta);
            rebuildIfNeeded();

            const int width = m_app.width();
            const int height = m_app.height();
            if (width <= 0 || height <= 0) {
                m_app.swapBuffers();
                continue;
            }

            m_hdr.resize(width, height);

            m_app.beginImGuiFrame();
            buildUi();

            render(static_cast<float>(m_timeline.time()), width, height, 0);

            if (m_wantScreenshot) {
                saveScreenshot(width, height);
                m_wantScreenshot = false;
            }

            m_app.endImGuiFrame();
            m_app.swapBuffers();

            if (delta > 0.0001) {
                const float instantaneous = static_cast<float>(1.0 / delta);
                m_fps = m_fps <= 0.0f ? instantaneous : glm::mix(m_fps, instantaneous, 0.08f);
            }
        }
        return 0;
    }

    int runExport(const Options& options) {
        artkit::ExportConfig config;
        config.output = options.output;
        config.width = options.width & ~1;
        config.height = options.height & ~1;
        config.fps = options.fps;
        config.duration = options.duration;
        config.keepFrames = options.keepFrames;

        // Explicit timestamps are a debugging aid: write PNGs, never a video.
        if (!options.times.empty()) {
            const std::filesystem::path output(config.output);
            if (output.extension() == ".mp4") {
                config.output = (output.parent_path() / (output.stem().string() + "_frames")).string();
            }
        }

        artkit::Recorder recorder;
        if (!recorder.begin(config)) {
            return 1;
        }

        m_hdr.resize(config.width, config.height);
        m_exportTarget.create(config.width, config.height, GL_RGBA8, false);

        const int total = options.smoke ? 3
                          : (!options.times.empty() ? static_cast<int>(options.times.size())
                                                    : recorder.frameCount());
        artkit::logInfo("exporting " + std::to_string(total) + " frames at " +
                        std::to_string(config.width) + "x" + std::to_string(config.height) +
                        " @" + std::to_string(config.fps) + " fps");

        const double started = m_app.elapsed();
        for (int frame = 0; frame < total; ++frame) {
            const float time = !options.times.empty()
                                   ? static_cast<float>(options.times[static_cast<std::size_t>(frame)])
                                   : (options.smoke
                                          ? 6.0f + static_cast<float>(frame) * 4.0f
                                          : static_cast<float>(frame) / static_cast<float>(config.fps));

            m_shader.pollHotReload(0.0);
            render(time, config.width, config.height, m_exportTarget.id());
            glBindFramebuffer(GL_FRAMEBUFFER, m_exportTarget.id());
            if (!recorder.capture(frame)) {
                return 1;
            }

            if (!options.smoke && !options.times.empty()) {
                artkit::logInfo("t=" + std::to_string(time) + " s -> frame " + std::to_string(frame));
            }

            if (!options.smoke && (frame % 60 == 0 || frame == total - 1)) {
                const double elapsed = m_app.elapsed() - started;
                const double rate = elapsed > 0.0 ? static_cast<double>(frame + 1) / elapsed : 0.0;
                artkit::logInfo("frame " + std::to_string(frame + 1) + "/" + std::to_string(total) +
                                " (" + std::to_string(static_cast<int>(rate)) + " fps render)");
            }
        }

        return recorder.finish() ? 0 : 1;
    }

private:
    void rebuildIfNeeded() {
        if (m_settings.quality == m_quality) {
            return;
        }
        const auto points = lycoris::buildPoints(m_layout, m_shape, m_settings.quality);
        m_points.upload(points);
        m_quality = m_settings.quality;
        artkit::logInfo("point cloud: " + std::to_string(m_points.count()) + " points");
    }

    void render(float time, int width, int height, unsigned int targetFbo) {
        std::vector<glm::vec4> origins;
        std::vector<glm::vec4> rotations;
        std::vector<glm::vec4> timings;
        origins.reserve(m_layout.flowers.size());
        rotations.reserve(m_layout.flowers.size());
        timings.reserve(m_layout.flowers.size());
        for (const auto& flower : m_layout.flowers) {
            origins.emplace_back(flower.origin, flower.scale);
            rotations.emplace_back(flower.rotation, flower.brightness);
            timings.emplace_back(flower.bloomStart, flower.bloomDuration, flower.seed, flower.petalAngle);
        }

        std::vector<glm::vec4> stemBases(lycoris::kMaxStems, glm::vec4(0.0f));
        std::vector<glm::vec4> stemHeads(lycoris::kMaxStems, glm::vec4(0.0f));
        for (std::size_t i = 0; i < m_layout.stems.size() && i < lycoris::kMaxStems; ++i) {
            stemBases[i] = glm::vec4(m_layout.stems[i].base, m_layout.stems[i].bend);
            stemHeads[i] = glm::vec4(m_layout.stems[i].head, m_layout.stems[i].width);
        }

        const std::vector<glm::vec3> petalBud(std::begin(m_shape.petalBud), std::end(m_shape.petalBud));
        const std::vector<glm::vec3> petalOpen(std::begin(m_shape.petalOpen), std::end(m_shape.petalOpen));
        const std::vector<glm::vec3> stamenBud(std::begin(m_shape.stamenBud), std::end(m_shape.stamenBud));
        const std::vector<glm::vec3> stamenOpen(std::begin(m_shape.stamenOpen), std::end(m_shape.stamenOpen));

        const float driftX = std::sin(time * 0.13f) * m_settings.drift;
        const float driftY = 0.02f + std::sin(time * 0.09f) * m_settings.drift * 0.5f;
        const glm::vec3 camera(driftX, driftY, m_settings.distance);
        const glm::vec3 target(0.0f, -0.12f, 0.0f);
        const glm::mat4 view = glm::lookAt(camera, target, glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 projection = glm::perspective(glm::radians(m_settings.fov),
                                                      static_cast<float>(width) / static_cast<float>(height),
                                                      0.05f,
                                                      50.0f);
        const glm::mat4 viewProjection = projection * view;

        m_hdr.bindAndClear(glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glEnable(GL_PROGRAM_POINT_SIZE);

        m_shader.bind();
        m_shader.set("uViewProj", viewProjection);
        m_shader.set("uCameraPos", camera);
        m_shader.set("uTime", time);
        m_shader.set("uPointSize", m_settings.pointSize);
        m_shader.set("uPixelScale", static_cast<float>(height) / 900.0f);
        m_shader.set("uPetalWidth", m_settings.petalWidth);
        m_shader.set("uPetalCup", m_settings.cup);
        m_shader.set("uAlpha", m_settings.alpha);
        m_shader.set("uFade", smoothstep01(0.0f, 1.2f, time) * (1.0f - smoothstep01(14.5f, 19.5f, time)));
        m_shader.set("uColorBoost", m_settings.colorBoost);
        m_shader.set("uWind", m_settings.wind);
        m_shader.set("uWindFrequency", m_settings.windFrequency);
        m_shader.set("uFocus", m_settings.focus);
        m_shader.set("uDof", m_settings.dof);
        m_shader.set("uPetalCount", m_shape.petalCount);

        m_shader.set("uFlowerOrigin", origins);
        m_shader.set("uFlowerRotation", rotations);
        m_shader.set("uFlowerTiming", timings);
        m_shader.setArray3("uPetalBud", petalBud);
        m_shader.setArray3("uPetalOpen", petalOpen);
        m_shader.setArray3("uStamenBud", stamenBud);
        m_shader.setArray3("uStamenOpen", stamenOpen);
        m_shader.set("uStemBase", stemBases);
        m_shader.set("uStemHead", stemHeads);

        m_shader.set("uColorWhite", m_settings.white);
        m_shader.set("uColorRed", m_settings.red);
        m_shader.set("uColorTip", m_settings.tip);
        m_shader.set("uColorAnther", m_settings.anther);

        m_points.draw();

        glDisable(GL_BLEND);
        glDisable(GL_PROGRAM_POINT_SIZE);

        artkit::PostParams params;
        params.exposure = m_settings.exposure;
        params.bloom = m_settings.bloom;
        params.bloomThreshold = m_settings.bloomThreshold;
        params.bloomKnee = 0.5f;
        params.grain = m_settings.grain;
        params.vignette = m_settings.vignette;
        params.saturation = 1.05f;

        glBindFramebuffer(GL_FRAMEBUFFER, targetFbo);
        m_post.render(m_hdr.texture(), params, time, width, height);
    }

    void buildUi() {
        if (!m_showUi) {
            return;
        }

        ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(340.0f, 720.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Lycoris / animation 01", &m_showUi);

        ImGui::Text("%.0f fps | %d points", m_fps, static_cast<int>(m_points.count()));
        ImGui::TextDisabled("Space pause  R restart  H UI  F12 shot");

        if (ImGui::CollapsingHeader("Timeline", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::Button(m_timeline.playing ? "Pause" : "Play")) {
                m_timeline.playing = !m_timeline.playing;
            }
            ImGui::SameLine();
            if (ImGui::Button("Restart")) {
                m_timeline.reset();
            }
            ImGui::SameLine();
            if (ImGui::Button("Reset view")) {
                m_settings = Settings{};
                m_timeline.setDuration(m_settings.duration);
            }
            float time = static_cast<float>(m_timeline.time());
            if (ImGui::SliderFloat("time", &time, 0.0f, static_cast<float>(m_timeline.duration()), "%.2f s")) {
                m_timeline.setTime(time);
            }
            float duration = static_cast<float>(m_settings.duration);
            if (ImGui::SliderFloat("loop", &duration, 8.0f, 40.0f, "%.1f s")) {
                m_settings.duration = duration;
                m_timeline.setDuration(duration);
            }
        }

        if (ImGui::CollapsingHeader("Flower", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderInt("density / petal", &m_settings.quality, 64, 900);
            ImGui::SliderFloat("petal width", &m_settings.petalWidth, 0.02f, 0.25f);
            ImGui::SliderFloat("cup", &m_settings.cup, 0.0f, 0.20f);
            ImGui::SliderFloat("point size", &m_settings.pointSize, 0.5f, 5.0f);
            ImGui::SliderFloat("alpha", &m_settings.alpha, 0.02f, 0.8f);
            ImGui::SliderFloat("wind", &m_settings.wind, 0.0f, 0.30f);
            ImGui::SliderFloat("wind freq", &m_settings.windFrequency, 0.0f, 3.0f);
        }

        if (ImGui::CollapsingHeader("Colors", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::ColorEdit3("white", &m_settings.white.x);
            ImGui::ColorEdit3("red", &m_settings.red.x);
            ImGui::ColorEdit3("tip", &m_settings.tip.x);
            ImGui::ColorEdit3("anther", &m_settings.anther.x);
            ImGui::SliderFloat("red progress", &m_settings.colorBoost, 0.0f, 1.0f);
        }

        if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("distance", &m_settings.distance, 2.0f, 8.0f);
            ImGui::SliderFloat("fov", &m_settings.fov, 15.0f, 60.0f);
            ImGui::SliderFloat("drift", &m_settings.drift, 0.0f, 0.25f);
            ImGui::SliderFloat("focus", &m_settings.focus, 2.5f, 6.0f);
            ImGui::SliderFloat("depth of field", &m_settings.dof, 0.0f, 2.0f);
        }

        if (ImGui::CollapsingHeader("Post", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("exposure", &m_settings.exposure, 0.2f, 3.0f);
            ImGui::SliderFloat("bloom", &m_settings.bloom, 0.0f, 2.5f);
            ImGui::SliderFloat("bloom threshold", &m_settings.bloomThreshold, 0.0f, 1.5f);
            ImGui::SliderFloat("grain", &m_settings.grain, 0.0f, 0.12f);
            ImGui::SliderFloat("vignette", &m_settings.vignette, 0.0f, 1.0f);
        }

        ImGui::Separator();
        if (ImGui::Button("Save params")) {
            saveParams();
        }
        ImGui::SameLine();
        if (ImGui::Button("Load params")) {
            loadParams();
            rebuildIfNeeded();
        }
        ImGui::SameLine();
        if (ImGui::Button("Screenshot")) {
            m_wantScreenshot = true;
        }

        if (m_shader.hasError()) {
            ImGui::Separator();
            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "shader error (old shader still active)");
            ImGui::TextWrapped("%s", m_shader.error().c_str());
        }

        ImGui::End();
    }

    void saveParams() {
        const std::filesystem::path path = std::filesystem::path(ARTKIT_APP_DIR) / "params.json";
        std::ofstream file(path);
        if (!file) {
            artkit::logError("cannot write " + path.string());
            return;
        }
        file << settingsToJson(m_settings).dump(2) << '\n';
        artkit::logInfo("params saved to " + path.string());
    }

    void loadParams() {
        const std::filesystem::path path = std::filesystem::path(ARTKIT_APP_DIR) / "params.json";
        if (!std::filesystem::exists(path)) {
            return;
        }
        std::ifstream file(path);
        if (!file) {
            return;
        }
        try {
            nlohmann::json json;
            file >> json;
            settingsFromJson(json, m_settings);
            m_quality = -1;
            artkit::logInfo("params loaded from " + path.string());
        } catch (const std::exception& error) {
            artkit::logError(std::string("invalid params.json: ") + error.what());
        }
    }

    void saveScreenshot(int width, int height) {
        const std::filesystem::path directory = std::filesystem::path(ARTKIT_APP_DIR) / "screenshots";
        std::error_code error;
        std::filesystem::create_directories(directory, error);

        char name[64] = {};
        std::snprintf(name, sizeof(name), "lycoris_%03d.png", m_screenshotIndex++);
        artkit::saveScreenshotPng(width, height, (directory / name).string());
    }

    artkit::Application m_app;
    artkit::Shader m_shader;
    artkit::PostFX m_post;
    artkit::Framebuffer m_hdr;
    artkit::Framebuffer m_exportTarget;
    artkit::Timeline m_timeline;
    Settings m_settings;
    lycoris::Layout m_layout;
    lycoris::Shape m_shape;
    artkit::PointCloud m_points;
    std::string m_shaderDir;
    int m_quality = -1;
    int m_screenshotIndex = 0;
    bool m_showUi = true;
    bool m_wantScreenshot = false;
    float m_fps = 0.0f;
};

} // namespace

int main(int argc, char** argv) {
    const Options options = parseOptions(argc, argv);

    artkit::AppConfig config;
    config.title = "Lycoris - animation 01";
    config.width = options.exportMode ? 320 : 1600;
    config.height = options.exportMode ? 180 : 900;
    config.visible = !options.exportMode;
    config.vsync = !options.exportMode;

    try {
        LycorisApp app(config, ARTKIT_SHADER_DIR);
        if (!app.initialize()) {
            return 1;
        }
        if (options.exportMode) {
            return app.runExport(options);
        }
        return app.runInteractive();
    } catch (const std::exception& error) {
        artkit::logError(error.what());
        return 1;
    }
}
