#pragma once

#include <glm/glm.hpp>

#include "artkit/gl.hpp"

namespace artkit {

class Framebuffer {
public:
    Framebuffer() = default;
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    void create(int width, int height, GLenum internalFormat = GL_RGBA16F, bool depth = false);
    void resize(int width, int height);
    void destroy();

    void bind() const;
    void bindAndClear(glm::vec4 color = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f)) const;

    GLuint texture() const { return m_texture; }
    GLuint id() const { return m_fbo; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    bool valid() const { return m_fbo != 0; }

private:
    GLuint m_fbo = 0;
    GLuint m_texture = 0;
    GLuint m_depth = 0;
    int m_width = 0;
    int m_height = 0;
    GLenum m_internalFormat = GL_RGBA16F;
    bool m_hasDepth = false;
};

} // namespace artkit
