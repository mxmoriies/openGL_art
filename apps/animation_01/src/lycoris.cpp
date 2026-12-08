#include "lycoris.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace lycoris {

namespace {

struct Rng {
    std::mt19937 engine{20240607u};
    float next() {
        return std::uniform_real_distribution<float>(0.0f, 1.0f)(engine);
    }
    float range(float low, float high) {
        return low + (high - low) * next();
    }
};

struct StemSpec {
    glm::vec3 base;
    glm::vec3 head;
    float bend;
    float scale;
    float bloomStart;
    int flowerCount;
    float spread;
    float tilt;
    float brightness;
};

const StemSpec kStems[] = {
    // base                       head                        bend   scale start count spread tilt  brightness
    {{-0.10f, -1.35f, 0.10f}, {-0.22f, 0.10f, 0.10f}, 0.10f, 0.46f, 1.6f, 3, 0.80f, -5.0f, 1.00f},
    {{0.50f, -1.35f, -0.30f}, {0.52f, 0.30f, -0.30f}, -0.14f, 0.38f, 2.9f, 3, 0.85f, 8.0f, 0.90f},
    {{-0.82f, -1.55f, 0.85f}, {-0.72f, -0.38f, 0.80f}, 0.18f, 0.60f, 4.1f, 2, 0.75f, -12.0f, 0.95f},
    {{-0.10f, -1.20f, -1.00f}, {-0.34f, 0.42f, -1.00f}, 0.06f, 0.28f, 2.2f, 3, 0.70f, 10.0f, 0.70f},
};

} // namespace

Layout defaultLayout() {
    Layout layout;
    struct StemRandom {
        explicit StemRandom(unsigned int seedValue) : engine(seedValue) {}
        std::mt19937 engine;
        float next() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(engine); }
    };
    StemRandom random(90125u);

    for (int stemIndex = 0; stemIndex < static_cast<int>(std::size(kStems)); ++stemIndex) {
        const StemSpec& spec = kStems[stemIndex];

        Stem stem;
        stem.base = spec.base;
        stem.head = spec.head;
        stem.bend = spec.bend;
        stem.width = 0.005f + 0.004f * (spec.scale / 0.58f);
        stem.brightness = spec.brightness;
        layout.stems.push_back(stem);

        for (int flowerIndex = 0; flowerIndex < spec.flowerCount; ++flowerIndex) {
            const float t = spec.flowerCount > 1
                                ? static_cast<float>(flowerIndex) / static_cast<float>(spec.flowerCount - 1) - 0.5f
                                : 0.0f;
            const float fan = t * spec.spread;

            Flower flower;
            flower.origin = spec.head +
                            glm::vec3(std::sin(fan) * 0.20f * spec.scale,
                                      0.05f * spec.scale - std::abs(t) * 0.04f * spec.scale,
                                      std::cos(fan * 1.7f) * 0.10f * spec.scale);
            flower.rotation = glm::vec3(spec.tilt + t * 18.0f,
                                        t * 26.0f + (random.next() - 0.5f) * 8.0f,
                                        t * 30.0f + (random.next() - 0.5f) * 12.0f);
            flower.scale = spec.scale * (0.88f + 0.20f * random.next());
            flower.bloomStart = spec.bloomStart + static_cast<float>(flowerIndex) * (0.55f + 0.25f * random.next());
            flower.bloomDuration = 2.6f + 0.9f * random.next();
            flower.brightness = spec.brightness;
            flower.petalAngle = random.next() * 6.2831853f;
            flower.seed = random.next();
            layout.flowers.push_back(flower);
        }
    }

    return layout;
}

Shape defaultShape() {
    Shape shape;
    shape.petalBud[0] = glm::vec3(0.00f, 0.00f, 0.00f);
    shape.petalBud[1] = glm::vec3(0.00f, 0.16f, 0.00f);
    shape.petalBud[2] = glm::vec3(0.01f, 0.30f, 0.01f);
    shape.petalBud[3] = glm::vec3(0.02f, 0.40f, 0.00f);

    shape.petalOpen[0] = glm::vec3(0.00f, 0.00f, 0.00f);
    shape.petalOpen[1] = glm::vec3(0.03f, 0.28f, 0.02f);
    shape.petalOpen[2] = glm::vec3(0.24f, 0.40f, 0.05f);
    shape.petalOpen[3] = glm::vec3(0.34f, 0.10f, 0.08f);

    shape.stamenBud[0] = glm::vec3(0.00f, 0.02f, 0.00f);
    shape.stamenBud[1] = glm::vec3(0.01f, 0.18f, 0.00f);
    shape.stamenBud[2] = glm::vec3(0.02f, 0.30f, 0.00f);
    shape.stamenBud[3] = glm::vec3(0.02f, 0.36f, 0.00f);

    shape.stamenOpen[0] = glm::vec3(0.00f, 0.02f, 0.00f);
    shape.stamenOpen[1] = glm::vec3(0.06f, 0.30f, 0.03f);
    shape.stamenOpen[2] = glm::vec3(0.36f, 0.50f, 0.08f);
    shape.stamenOpen[3] = glm::vec3(0.62f, 0.34f, 0.12f);

    shape.petalCount = 6;
    shape.stamenCount = 6;
    return shape;
}

std::vector<artkit::PointVertex> buildPoints(const Layout& layout,
                                             const Shape& shape,
                                             int pointsPerPetal) {
    std::vector<artkit::PointVertex> points;
    Rng rng;

    const int perPetal = std::clamp(pointsPerPetal, 48, 1200);
    const int perStamen = std::max(40, perPetal / 3);
    const int perAnther = 14;

    const int flowerCount = std::min(static_cast<int>(layout.flowers.size()), kMaxFlowers);
    for (int flowerIndex = 0; flowerIndex < flowerCount; ++flowerIndex) {
        for (int petal = 0; petal < shape.petalCount; ++petal) {
            for (int i = 0; i < perPetal; ++i) {
                const float u = (static_cast<float>(i) + rng.next()) / static_cast<float>(perPetal);

                // 55% of the points hug the petal rim, which draws the silhouette.
                float v = 0.0f;
                if (rng.next() < 0.55f) {
                    const float side = rng.next() < 0.5f ? -1.0f : 1.0f;
                    v = side * std::pow(rng.next(), 0.45f);
                } else {
                    v = rng.next() * 2.0f - 1.0f;
                }

                artkit::PointVertex vertex;
                vertex.data0 = glm::vec4(u, v, 0.0f, rng.next());
                vertex.data1 = glm::vec4(static_cast<float>(flowerIndex),
                                         static_cast<float>(petal),
                                         0.70f + 0.65f * rng.next(),
                                         rng.next());
                points.push_back(vertex);
            }
        }

        for (int stamen = 0; stamen < shape.stamenCount; ++stamen) {
            for (int i = 0; i < perStamen; ++i) {
                const float u = (static_cast<float>(i) + rng.next()) / static_cast<float>(perStamen);
                artkit::PointVertex vertex;
                vertex.data0 = glm::vec4(u, rng.next() * 2.0f - 1.0f, 1.0f, rng.next());
                vertex.data1 = glm::vec4(static_cast<float>(flowerIndex),
                                         static_cast<float>(stamen),
                                         0.85f + 0.30f * rng.next(),
                                         rng.next());
                points.push_back(vertex);
            }
            for (int i = 0; i < perAnther; ++i) {
                artkit::PointVertex vertex;
                vertex.data0 = glm::vec4(1.0f, rng.next() * 2.0f - 1.0f, 2.0f, rng.next());
                vertex.data1 = glm::vec4(static_cast<float>(flowerIndex),
                                         static_cast<float>(stamen),
                                         1.1f + 0.6f * rng.next(),
                                         rng.next());
                points.push_back(vertex);
            }
        }
    }

    const int stemCount = std::min(static_cast<int>(layout.stems.size()), kMaxStems);
    for (int stemIndex = 0; stemIndex < stemCount; ++stemIndex) {
        constexpr int kStemPoints = 700;
        for (int i = 0; i < kStemPoints; ++i) {
            const float u = (static_cast<float>(i) + rng.next()) / static_cast<float>(kStemPoints);
            artkit::PointVertex vertex;
            vertex.data0 = glm::vec4(u, rng.next() * 2.0f - 1.0f, 3.0f, rng.next());
            vertex.data1 = glm::vec4(static_cast<float>(stemIndex), 0.0f, 1.0f, 0.35f + 0.45f * rng.next());
            points.push_back(vertex);
        }
    }

    return points;
}

} // namespace lycoris
