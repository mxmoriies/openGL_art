#version 460 core

in vec3 vColor;
in float vSoft;

out vec4 fragColor;

void main() {
    vec2 d = gl_PointCoord * 2.0 - 1.0;
    float radius = dot(d, d);
    if (radius > 1.0) {
        discard;
    }
    float alpha = 1.0 - smoothstep(0.05, 1.0, radius);
    alpha = pow(alpha, 1.6) * vSoft;
    fragColor = vec4(vColor * alpha, 1.0);
}
