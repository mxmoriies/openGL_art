#pragma once

#include <cstddef>
#include <vector>

#include <glm/glm.hpp>

#include "artkit/gl.hpp"

namespace artkit {

// data0 = (u, v, kind, seed)
// data1 = (flowerOrStemIndex, petalIndex, sizeMultiplier, colorBias)
struct PointVertex {
    glm::vec4 data0{0.0f};
    glm::vec4 data1{0.0f};
};

class PointCloud {
public:
    PointCloud() = default;
    ~PointCloud();

    PointCloud(const PointCloud&) = delete;
    PointCloud& operator=(const PointCloud&) = delete;

    void upload(const std::vector<PointVertex>& points);
    void draw() const;

    std::size_t count() const { return m_count; }
    bool empty() const { return m_count == 0; }

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    std::size_t m_count = 0;
};

} // namespace artkit
