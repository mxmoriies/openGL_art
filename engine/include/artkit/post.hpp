#pragma once

#include "artkit/framebuffer.hpp"
#include "artkit/gl.hpp"
#include "artkit/shader.hpp"

namespace artkit {

struct PostParams {
    float exposure = 1.0f;
    float bloom = 0.9f;
    float bloomThreshold = 0.85f;
    float bloomKnee = 0.5f;
    float grain = 0.03f;
    float vignette = 0.4f;
    float saturation = 1.05f;
};

class PostFX {
public:
    PostFX();
    ~PostFX();

    PostFX(const PostFX&) = delete;
    PostFX& operator=(const PostFX&) = delete;

    void resize(int width, int height);

    // Renders the HDR input into the currently bound framebuffer, at outWidth x outHeight.
    void render(GLuint hdrTexture,
                const PostParams& params,
                float time,
                int outWidth,
                int outHeight);

private:
    void drawFullscreen() const;

    Shader m_bright;
    Shader m_downsample;
    Shader m_blur;
    Shader m_composite;
    Framebuffer m_levels[3][2];
    GLuint m_vao = 0;
    int m_width = 0;
    int m_height = 0;
};

} // namespace artkit
