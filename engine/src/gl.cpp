#include "artkit/gl.hpp"

#include <cstdio>

#if defined(_WIN32)
#define ARTKIT_APIENTRY __stdcall
#else
#define ARTKIT_APIENTRY
#endif

namespace artkit {

const char* glErrorName(GLenum error) {
    switch (error) {
    case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
    case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
    case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
    case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
    case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
    case GL_STACK_UNDERFLOW: return "GL_STACK_UNDERFLOW";
    case GL_STACK_OVERFLOW: return "GL_STACK_OVERFLOW";
    default: return "GL_UNKNOWN_ERROR";
    }
}

void glCheck(const char* where) {
    GLenum error = GL_NO_ERROR;
    while ((error = glGetError()) != GL_NO_ERROR) {
        std::fprintf(stderr, "[gl] %s (0x%04X) at %s\n", glErrorName(error), error, where);
    }
}

static void ARTKIT_APIENTRY debugCallback(GLenum /*source*/,
                                          GLenum type,
                                          GLuint /*id*/,
                                          GLenum severity,
                                          GLsizei /*length*/,
                                          const GLchar* message,
                                          const void* /*userParam*/) {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) {
        return;
    }
    const char* label = (type == GL_DEBUG_TYPE_ERROR) ? "gl-error" : "gl-debug";
    std::fprintf(stderr, "[%s] %s\n", label, message);
}

void installGLDebugCallback() {
    if (!GLAD_GL_VERSION_4_3) {
        return;
    }
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(debugCallback, nullptr);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
}

} // namespace artkit
