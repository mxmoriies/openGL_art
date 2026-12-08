#include "artkit/post.hpp"

#include "artkit/log.hpp"

#include <algorithm>
#include <cmath>

namespace artkit {

namespace {

constexpr const char* kFullscreenVertex = R"(#version 460 core
out vec2 vUv;

void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUv = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)";

constexpr const char* kBrightFragment = R"(#version 460 core
in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uSource;
uniform float uThreshold;
uniform float uKnee;

void main() {
    vec3 color = texture(uSource, vUv).rgb;
    float brightness = max(color.r, max(color.g, color.b));
    float knee = max(uKnee, 1e-4);
    float soft = clamp(brightness - uThreshold + knee, 0.0, 2.0 * knee);
    soft = soft * soft / (4.0 * knee);
    float contribution = max(soft, brightness - uThreshold) / max(brightness, 1e-4);
    fragColor = vec4(color * contribution, 1.0);
}
)";

constexpr const char* kDownsampleFragment = R"(#version 460 core
in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uSource;
uniform vec2 uTexel;

void main() {
    vec3 color = texture(uSource, vUv + uTexel * vec2(-0.5, -0.5)).rgb;
    color += texture(uSource, vUv + uTexel * vec2(0.5, -0.5)).rgb;
    color += texture(uSource, vUv + uTexel * vec2(-0.5, 0.5)).rgb;
    color += texture(uSource, vUv + uTexel * vec2(0.5, 0.5)).rgb;
    fragColor = vec4(color * 0.25, 1.0);
}
)";

constexpr const char* kBlurFragment = R"(#version 460 core
in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uSource;
uniform vec2 uDirection;

void main() {
    vec3 sum = texture(uSource, vUv).rgb * 0.2270270270;
    sum += (texture(uSource, vUv + uDirection * 1.3846153846).rgb +
            texture(uSource, vUv - uDirection * 1.3846153846).rgb) * 0.3162162162;
    sum += (texture(uSource, vUv + uDirection * 3.2307692308).rgb +
            texture(uSource, vUv - uDirection * 3.2307692308).rgb) * 0.0702702703;
    fragColor = vec4(sum, 1.0);
}
)";

constexpr const char* kCompositeFragment = R"(#version 460 core
in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uHdr;
uniform sampler2D uBloom0;
uniform sampler2D uBloom1;
uniform sampler2D uBloom2;
uniform float uExposure;
uniform float uBloom;
uniform float uGrain;
uniform float uVignette;
uniform float uSaturation;
uniform float uTime;
uniform vec2 uResolution;

vec3 aces(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main() {
    vec3 color = texture(uHdr, vUv).rgb;
    vec3 bloom = texture(uBloom0, vUv).rgb * 0.55
               + texture(uBloom1, vUv).rgb * 0.30
               + texture(uBloom2, vUv).rgb * 0.15;
    color += bloom * uBloom;

    color *= uExposure;

    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(vec3(luminance), color, uSaturation);

    color = aces(color);
    color = pow(max(color, 0.0), vec3(1.0 / 2.2));

    vec2 q = vUv - 0.5;
    q.x *= uResolution.x / max(uResolution.y, 1.0);
    float vignette = smoothstep(0.92, 0.24, length(q));
    color *= mix(1.0, vignette, uVignette);

    float grain = hash12(gl_FragCoord.xy + vec2(uTime * 61.7, uTime * 41.3)) - 0.5;
    color += grain * uGrain;

    fragColor = vec4(max(color, 0.0), 1.0);
}
)";

} // namespace

PostFX::PostFX() {
    if (!m_bright.loadSource(kFullscreenVertex, kBrightFragment, "post/bright")) {
        logError("failed to build bright pass");
    }
    if (!m_downsample.loadSource(kFullscreenVertex, kDownsampleFragment, "post/downsample")) {
        logError("failed to build downsample pass");
    }
    if (!m_blur.loadSource(kFullscreenVertex, kBlurFragment, "post/blur")) {
        logError("failed to build blur pass");
    }
    if (!m_composite.loadSource(kFullscreenVertex, kCompositeFragment, "post/composite")) {
        logError("failed to build composite pass");
    }

    for (auto& shader : {&m_bright, &m_downsample, &m_blur, &m_composite}) {
        shader->setHotReload(false);
    }

    glGenVertexArrays(1, &m_vao);
}

PostFX::~PostFX() {
    if (m_vao != 0) {
        glDeleteVertexArrays(1, &m_vao);
    }
}

void PostFX::resize(int width, int height) {
    if (width == m_width && height == m_height && m_levels[0][0].valid()) {
        return;
    }
    m_width = std::max(1, width);
    m_height = std::max(1, height);

    int levelWidth = std::max(1, m_width / 2);
    int levelHeight = std::max(1, m_height / 2);
    for (auto& level : m_levels) {
        level[0].resize(levelWidth, levelHeight);
        level[1].resize(levelWidth, levelHeight);
        levelWidth = std::max(1, levelWidth / 2);
        levelHeight = std::max(1, levelHeight / 2);
    }
}

void PostFX::drawFullscreen() const {
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}

void PostFX::render(GLuint hdrTexture,
                    const PostParams& params,
                    float time,
                    int outWidth,
                    int outHeight) {
    // Capture the caller's target *before* resize(): creating the bloom levels
    // binds framebuffer 0, which would otherwise redirect the composite pass.
    GLint previousFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFbo);

    resize(outWidth, outHeight);

    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hdrTexture);
    m_levels[0][0].bind();
    m_bright.bind();
    m_bright.set("uSource", 0);
    m_bright.set("uThreshold", params.bloomThreshold);
    m_bright.set("uKnee", params.bloomKnee);
    drawFullscreen();

    for (int level = 1; level < 3; ++level) {
        const Framebuffer& source = m_levels[level - 1][0];
        m_levels[level][0].bind();
        m_downsample.bind();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, source.texture());
        m_downsample.set("uSource", 0);
        m_downsample.set("uTexel", glm::vec2(1.0f / static_cast<float>(source.width()),
                                             1.0f / static_cast<float>(source.height())));
        drawFullscreen();
    }

    for (int level = 0; level < 3; ++level) {
        const int width = m_levels[level][0].width();
        const int height = m_levels[level][0].height();

        m_levels[level][1].bind();
        m_blur.bind();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_levels[level][0].texture());
        m_blur.set("uSource", 0);
        m_blur.set("uDirection", glm::vec2(1.0f / static_cast<float>(width), 0.0f));
        drawFullscreen();

        m_levels[level][0].bind();
        m_blur.bind();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_levels[level][1].texture());
        m_blur.set("uSource", 0);
        m_blur.set("uDirection", glm::vec2(0.0f, 1.0f / static_cast<float>(height)));
        drawFullscreen();
    }

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFbo));
    glViewport(0, 0, outWidth, outHeight);

    m_composite.bind();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hdrTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_levels[0][0].texture());
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_levels[1][0].texture());
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, m_levels[2][0].texture());

    m_composite.set("uHdr", 0);
    m_composite.set("uBloom0", 1);
    m_composite.set("uBloom1", 2);
    m_composite.set("uBloom2", 3);
    m_composite.set("uExposure", params.exposure);
    m_composite.set("uBloom", params.bloom);
    m_composite.set("uGrain", params.grain);
    m_composite.set("uVignette", params.vignette);
    m_composite.set("uSaturation", params.saturation);
    m_composite.set("uTime", time);
    m_composite.set("uResolution", glm::vec2(static_cast<float>(outWidth), static_cast<float>(outHeight)));
    drawFullscreen();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace artkit
