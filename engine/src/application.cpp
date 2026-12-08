#include "artkit/application.hpp"

#include "artkit/gl.hpp"
#include "artkit/log.hpp"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <stdexcept>
#include <string>

namespace artkit {

namespace {

void glfwErrorCallback(int code, const char* description) {
    logError("GLFW error " + std::to_string(code) + ": " + (description ? description : "unknown"));
}

std::string glString(GLenum name) {
    const GLubyte* value = glGetString(name);
    return value ? reinterpret_cast<const char*>(value) : "<unknown>";
}

} // namespace

Application::Application(const AppConfig& config) {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        throw std::runtime_error("glfwInit() failed");
    }
    m_glfwInitialized = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, config.glMajor);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, config.glMinor);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
    glfwWindowHint(GLFW_VISIBLE, config.visible ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, config.resizable ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_SAMPLES, 0);
    glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);

    m_window = glfwCreateWindow(config.width, config.height, config.title.c_str(), nullptr, nullptr);
    if (!m_window) {
        glfwTerminate();
        m_glfwInitialized = false;
        throw std::runtime_error("Failed to create the GLFW window (OpenGL context request failed)");
    }

    glfwMakeContextCurrent(m_window);
    glfwSetWindowUserPointer(m_window, this);
    glfwSetScrollCallback(m_window, [](GLFWwindow* window, double /*x*/, double y) {
        auto* self = static_cast<Application*>(glfwGetWindowUserPointer(window));
        if (self) {
            self->m_scroll += static_cast<float>(y);
        }
    });

    const int version = gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress));
    if (version == 0) {
        throw std::runtime_error("gladLoadGL() failed");
    }

    glfwSwapInterval(config.vsync ? 1 : 0);
    installGLDebugCallback();

    logInfo("OpenGL  " + glString(GL_VERSION));
    logInfo("GPU     " + glString(GL_RENDERER));
    logInfo("GLSL    " + glString(GL_SHADING_LANGUAGE_VERSION));
}

Application::~Application() {
    shutdownImGui();
    if (m_window) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    if (m_glfwInitialized) {
        glfwTerminate();
        m_glfwInitialized = false;
    }
}

bool Application::shouldClose() const {
    return m_window != nullptr && glfwWindowShouldClose(m_window);
}

void Application::requestClose() {
    if (m_window) {
        glfwSetWindowShouldClose(m_window, GLFW_TRUE);
    }
}

void Application::pollEvents() {
    m_scroll = 0.0f;
    glfwPollEvents();

    m_keysPrev = m_keys;
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key) {
        m_keys[static_cast<std::size_t>(key)] =
            (glfwGetKey(m_window, key) == GLFW_PRESS) ? 1u : 0u;
    }

    m_buttonsPrev = m_buttons;
    for (int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; ++button) {
        m_buttons[static_cast<std::size_t>(button)] =
            (glfwGetMouseButton(m_window, button) == GLFW_PRESS) ? 1u : 0u;
    }

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(m_window, &x, &y);
    m_mouse = glm::vec2(static_cast<float>(x), static_cast<float>(y));
    m_mouseDelta = m_mouse - m_mousePrev;
    m_mousePrev = m_mouse;
}

void Application::swapBuffers() {
    glfwSwapBuffers(m_window);
}

double Application::elapsed() const {
    return glfwGetTime();
}

int Application::width() const {
    int w = 0;
    int h = 0;
    glfwGetFramebufferSize(m_window, &w, &h);
    return w;
}

int Application::height() const {
    int w = 0;
    int h = 0;
    glfwGetFramebufferSize(m_window, &w, &h);
    return h;
}

float Application::aspect() const {
    const int w = width();
    const int h = height();
    return h > 0 ? static_cast<float>(w) / static_cast<float>(h) : 1.0f;
}

bool Application::keyDown(int key) const {
    if (key < 0 || key >= kKeyCount) {
        return false;
    }
    return m_keys[static_cast<std::size_t>(key)] != 0;
}

bool Application::keyPressed(int key) const {
    if (key < 0 || key >= kKeyCount) {
        return false;
    }
    const auto index = static_cast<std::size_t>(key);
    return m_keys[index] != 0 && m_keysPrev[index] == 0;
}

bool Application::mouseDown(int button) const {
    if (button < 0 || button >= kButtonCount) {
        return false;
    }
    return m_buttons[static_cast<std::size_t>(button)] != 0;
}

glm::vec2 Application::mousePos() const {
    return m_mouse;
}

glm::vec2 Application::mouseDelta() const {
    return m_mouseDelta;
}

float Application::scrollDelta() const {
    return m_scroll;
}

void Application::setCursorCaptured(bool captured) {
    glfwSetInputMode(m_window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

void Application::initImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    m_imgui = ImGui::GetCurrentContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = "imgui.ini";

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 3.0f;
    style.WindowPadding = ImVec2(10.0f, 10.0f);

    ImGui_ImplGlfw_InitForOpenGL(m_window, true);
    ImGui_ImplOpenGL3_Init("#version 460");
}

void Application::beginImGuiFrame() {
    if (!m_imgui) {
        return;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Application::endImGuiFrame() {
    if (!m_imgui) {
        return;
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Application::shutdownImGui() {
    if (!m_imgui) {
        return;
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    m_imgui = nullptr;
}

} // namespace artkit
