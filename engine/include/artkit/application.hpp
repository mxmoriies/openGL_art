#pragma once

#include <array>
#include <string>

#include <glm/glm.hpp>

struct GLFWwindow;
struct ImGuiContext;

namespace artkit {

struct AppConfig {
    std::string title = "artkit";
    int width = 1600;
    int height = 900;
    bool visible = true;
    bool resizable = true;
    bool vsync = true;
    int glMajor = 4;
    int glMinor = 6;
};

class Application {
public:
    explicit Application(const AppConfig& config);
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    GLFWwindow* window() const { return m_window; }
    bool shouldClose() const;
    void requestClose();
    void pollEvents();
    void swapBuffers();

    double elapsed() const;
    int width() const;
    int height() const;
    float aspect() const;

    bool keyDown(int key) const;
    bool keyPressed(int key) const;
    bool mouseDown(int button) const;
    glm::vec2 mousePos() const;
    glm::vec2 mouseDelta() const;
    float scrollDelta() const;
    void setCursorCaptured(bool captured);

    bool imguiAvailable() const { return m_imgui != nullptr; }
    void initImGui();
    void beginImGuiFrame();
    void endImGuiFrame();
    void shutdownImGui();

private:
    GLFWwindow* m_window = nullptr;
    ImGuiContext* m_imgui = nullptr;
    bool m_glfwInitialized = false;

    static constexpr int kKeyCount = 512;
    static constexpr int kButtonCount = 8;

    std::array<unsigned char, kKeyCount> m_keys{};
    std::array<unsigned char, kKeyCount> m_keysPrev{};
    std::array<unsigned char, kButtonCount> m_buttons{};
    std::array<unsigned char, kButtonCount> m_buttonsPrev{};

    glm::vec2 m_mouse{0.0f};
    glm::vec2 m_mousePrev{0.0f};
    glm::vec2 m_mouseDelta{0.0f};
    float m_scroll = 0.0f;
};

} // namespace artkit
