#version 460 core

layout(location = 0) in vec4 aData0; // u, v, kind (0 petal, 1 stamen, 2 anther, 3 stem), seed
layout(location = 1) in vec4 aData1; // index, part, size, bias

uniform mat4 uViewProj;
uniform vec3 uCameraPos;
uniform float uTime;
uniform float uPointSize;
uniform float uPixelScale;
uniform float uPetalWidth;
uniform float uPetalCup;
uniform float uAlpha;
uniform float uFade;
uniform float uColorBoost;
uniform float uWind;
uniform float uWindFrequency;
uniform float uFocus;
uniform float uDof;
uniform int uPetalCount;

uniform vec4 uFlowerOrigin[16];
uniform vec4 uFlowerRotation[16];
uniform vec4 uFlowerTiming[16]; // start, duration, seed, petalAngle

uniform vec3 uPetalBud[4];
uniform vec3 uPetalOpen[4];
uniform vec3 uStamenBud[4];
uniform vec3 uStamenOpen[4];

uniform vec4 uStemBase[8]; // xyz base, w bend
uniform vec4 uStemHead[8]; // xyz head, w width

uniform vec3 uColorWhite;
uniform vec3 uColorRed;
uniform vec3 uColorTip;
uniform vec3 uColorAnther;

out vec3 vColor;
out float vSoft;

const float PI = 3.14159265359;
const float TAU = 6.28318530718;

vec3 bezier(vec3 a, vec3 b, vec3 c, vec3 d, float t) {
    float s = 1.0 - t;
    return s * s * s * a + 3.0 * s * s * t * b + 3.0 * s * t * t * c + t * t * t * d;
}

vec3 bezierTangent(vec3 a, vec3 b, vec3 c, vec3 d, float t) {
    float s = 1.0 - t;
    return 3.0 * s * s * (b - a) + 6.0 * s * t * (c - b) + 3.0 * t * t * (d - c);
}

mat3 eulerMatrix(vec3 degrees) {
    vec3 r = radians(degrees);
    float cx = cos(r.x), sx = sin(r.x);
    float cy = cos(r.y), sy = sin(r.y);
    float cz = cos(r.z), sz = sin(r.z);
    mat3 rx = mat3(1.0, 0.0, 0.0, 0.0, cx, -sx, 0.0, sx, cx);
    mat3 ry = mat3(cy, 0.0, sy, 0.0, 1.0, 0.0, -sy, 0.0, cy);
    mat3 rz = mat3(cz, -sz, 0.0, sz, cz, 0.0, 0.0, 0.0, 1.0);
    return rz * ry * rx;
}

mat2 rotate2d(float angle) {
    float c = cos(angle);
    float s = sin(angle);
    return mat2(c, s, -s, c);
}

float hash11(float p) {
    p = fract(p * 0.1031);
    p *= p + 33.33;
    p *= p + p;
    return fract(p);
}

float bloomProgress(int index) {
    vec4 timing = uFlowerTiming[index];
    float duration = max(timing.y, 0.05);
    float p = clamp((uTime - timing.x) / duration, 0.0, 1.0);
    return p * p * (3.0 - 2.0 * p);
}

void main() {
    float u = aData0.x;
    float v = aData0.y;
    float kind = aData0.z;
    float seed = aData0.w;

    vec3 world = vec3(0.0);
    vec3 color = uColorWhite;
    float softness = 1.0;
    float sizeMultiplier = aData1.z;

    if (kind > 2.5) {
        int stemIndex = int(aData1.x + 0.5);
        vec3 base = uStemBase[stemIndex].xyz;
        vec3 head = uStemHead[stemIndex].xyz;
        float bend = uStemBase[stemIndex].w;
        float width = uStemHead[stemIndex].w;

        vec3 position = mix(base, head, u);
        position.x += bend * sin(u * PI);
        position.x += sign(v) * width * (0.45 + 0.55 * hash11(seed * 91.7));
        position.y += (hash11(seed * 37.1) - 0.5) * width * 0.6;
        world = position;

        color = vec3(0.55, 0.075, 0.06) * (0.45 + aData1.w);
        softness = 0.8;
        sizeMultiplier = 0.9;
    } else {
        int flowerIndex = int(aData1.x + 0.5);
        int partIndex = int(aData1.y + 0.5);

        vec4 originData = uFlowerOrigin[flowerIndex];
        vec3 origin = originData.xyz;
        float scale = originData.w;
        vec3 rotation = uFlowerRotation[flowerIndex].xyz;
        float brightness = uFlowerRotation[flowerIndex].w;
        float petalAngle = uFlowerTiming[flowerIndex].w;

        float p = bloomProgress(flowerIndex);
        bool isPetal = kind < 0.5;
        bool isAnther = kind > 1.5;

        vec3 p0 = isPetal ? mix(uPetalBud[0], uPetalOpen[0], p) : mix(uStamenBud[0], uStamenOpen[0], p);
        vec3 p1 = isPetal ? mix(uPetalBud[1], uPetalOpen[1], p) : mix(uStamenBud[1], uStamenOpen[1], p);
        vec3 p2 = isPetal ? mix(uPetalBud[2], uPetalOpen[2], p) : mix(uStamenBud[2], uStamenOpen[2], p);
        vec3 p3 = isPetal ? mix(uPetalBud[3], uPetalOpen[3], p) : mix(uStamenBud[3], uStamenOpen[3], p);

        float growth = isPetal ? mix(0.32, 1.0, p) : mix(0.22, 1.0, sqrt(p));
        float t = isAnther ? 1.0 : clamp(u * growth, 0.0, 1.0);

        vec3 spine = bezier(p0, p1, p2, p3, t);
        vec3 tangent = normalize(bezierTangent(p0, p1, p2, p3, t) + vec3(0.0, 1e-5, 0.0));
        vec3 normal = normalize(vec3(-tangent.y, tangent.x, 0.0));

        vec3 local;
        if (isPetal) {
            float width = uPetalWidth * sin(PI * pow(t, 0.62)) * (1.0 - 0.32 * t);
            width *= mix(0.55, 1.0, p);
            float edge = 1.0 + 0.20 * sin(t * 9.0 + seed * TAU);
            local = spine + normal * (v * width * edge);
            local.z += uPetalCup * sin(PI * t) * (v * v - 0.33);
        } else if (isAnther) {
            vec3 tip = bezier(p0, p1, p2, p3, 1.0);
            vec3 jitter = normalize(vec3(hash11(seed * 11.0) - 0.5,
                                         hash11(seed * 23.0) - 0.5,
                                         hash11(seed * 41.0) - 0.5) + vec3(1e-4));
            local = tip + jitter * (0.010 + 0.014 * hash11(seed * 7.0));
        } else {
            local = spine + normal * (v * 0.004) + vec3(0.0, 0.0, v * 0.003);
        }

        float angle = petalAngle + float(partIndex) * TAU / float(uPetalCount);
        if (!isPetal) {
            angle += TAU / float(uPetalCount) * 0.5;
        }
        local.xy = rotate2d(angle) * local.xy;

        float sway = uWind * (0.15 + 0.85 * u) *
                     sin(uTime * uWindFrequency + seed * TAU + spine.y * 2.0);
        local.xy = rotate2d(sway) * local.xy;

        mat3 rotationMatrix = eulerMatrix(rotation);
        world = rotationMatrix * (local * scale) + origin;

        float redAmount = smoothstep(0.18, 0.95, p * (0.55 + 0.95 * u));
        redAmount = max(redAmount, uColorBoost * smoothstep(0.25, 0.95, p) * 0.9);

        vec3 baseColor = mix(uColorWhite, uColorRed, redAmount);
        baseColor = mix(baseColor, uColorTip, redAmount * smoothstep(0.55, 1.0, u) * 0.55);
        if (!isPetal) {
            baseColor = mix(uColorWhite, uColorRed, redAmount * 0.85);
        }
        if (isAnther) {
            baseColor = mix(uColorAnther, uColorTip, 0.15);
        }

        float variation = 0.78 + 0.44 * hash11(seed * 53.13);
        color = baseColor * variation * brightness;
    }

    vec4 clip = uViewProj * vec4(world, 1.0);
    gl_Position = clip;

    float distanceToCamera = length(world - uCameraPos);
    float coc = clamp(abs(distanceToCamera - uFocus) / max(uFocus, 0.001) * uDof, 0.0, 1.0);

    float sizePixels = uPointSize * sizeMultiplier * uPixelScale *
                       (1.0 + 1.8 * coc) * (6.5 / max(distanceToCamera, 0.5));
    if (kind > 1.5 && kind < 2.5) {
        sizePixels *= 1.35;
    }
    gl_PointSize = clamp(sizePixels, 1.0, 12.0);

    float alpha = uAlpha * (0.55 + 0.9 * aData1.w) * (1.0 - 0.5 * coc) * uFade;

    vColor = color * alpha;
    vSoft = mix(1.0, 0.7, coc);
}
