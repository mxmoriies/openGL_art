#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "artkit/points.hpp"

namespace lycoris {

constexpr int kMaxFlowers = 16;
constexpr int kMaxStems = 8;

struct Flower {
    glm::vec3 origin{0.0f};
    glm::vec3 rotation{0.0f};   // degrees
    float scale = 0.35f;
    float bloomStart = 1.5f;
    float bloomDuration = 3.0f;
    float brightness = 1.0f;
    float petalAngle = 0.0f;
    float seed = 0.0f;
};

struct Stem {
    glm::vec3 base{0.0f};
    glm::vec3 head{0.0f};
    float bend = 0.0f;
    float width = 0.006f;
    float brightness = 0.6f;
};

struct Layout {
    std::vector<Stem> stems;
    std::vector<Flower> flowers;
};

// Control points of the petal/stamen spine, in flower-local space.
struct Shape {
    glm::vec3 petalBud[4]{};
    glm::vec3 petalOpen[4]{};
    glm::vec3 stamenBud[4]{};
    glm::vec3 stamenOpen[4]{};
    int petalCount = 6;
    int stamenCount = 6;
};

Layout defaultLayout();
Shape defaultShape();

std::vector<artkit::PointVertex> buildPoints(const Layout& layout,
                                             const Shape& shape,
                                             int pointsPerPetal);

} // namespace lycoris
