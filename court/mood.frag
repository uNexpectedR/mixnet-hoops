#version 440
// Light and weather over the court, for the free throw challenge: the lights go out but for the ring and a beam on each
// shooter, wind streaks across, the edges close in before the last ball and throb with a heart. Uniforms come from
// ui/qml/Mood.qml; everything in pixels.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float dark;   // the lights: 0 on, 1 out
    float hush;   // the edges: 0 open, 1 closed in
    float beat;   // 0-1, a heart has just beaten
    float wind;   // -3 to 3, to the right
    float blown;  // how far it has blown so far
    float time;
    float flash;  // cameras in the crowd
    vec4 size;    // width, height
    vec4 ring;    // x, y, pixels a metre there, how much it glows
    mat4 who;     // four shooters: x, their feet, pixels a metre there, lit 0-1
    mat4 tint;    // … and their colours
};

float hash(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

void main() {
    vec2 p = qt_TexCoord0 * size.xy, q = (qt_TexCoord0 - 0.5) * 2.0;
    float edge = length(q * vec2(0.86, 0.94)), lit = 0.0;
    vec3 add = vec3(0);
    if (dark > 0.004) {
        vec2 r = (p - ring.xy) / max(1.0, ring.z);
        float halo = length((r - vec2(0, -0.35)) / vec2(1.75, 1.45));
        lit = 0.92 * smoothstep(1.0, 0.25, halo);
        add += vec3(1.0, 0.62, 0.30) * (0.20 * exp(-dot(r, r) * 1.6) + 0.05 * exp(-halo * 2.2)) * ring.w * dark;
        // from high up, wider towards the floor, and a pool of light at their feet
        for (int i = 0; i < 4; i++) {
            vec4 w = who[i];
            if (w.w < 0.01)
                continue;
            float top = -0.12 * size.y, t = clamp((p.y - top) / max(1.0, w.y - top), 0.0, 1.0),
                  half_ = w.z * mix(0.16, 0.92, t), x = p.x - w.x, in_ = smoothstep(half_, half_ * 0.62, abs(x)),
                  body = smoothstep(w.y - 2.9 * w.z, w.y - 2.2 * w.z, p.y);
            vec2 g = vec2(x / (w.z * 1.02), (p.y - w.y) / (w.z * 0.34));
            float pool = smoothstep(1.0, 0.55, length(g)), beam = p.y < w.y ? in_ : pool;
            lit = max(lit, w.w * beam * mix(0.10, 0.94, max(body, pool)));
            float dust = noise(vec2(x * 0.045 + time * 0.25, p.y * 0.045 - time * 0.5)) *
                         noise(vec2(x * 0.011 - time * 0.1, p.y * 0.008));
            vec3 c = mix(tint[i].rgb, vec3(1.0, 0.95, 0.86), 0.45);
            add += c * w.w * dark * (p.y < w.y ? in_ * (0.055 + 0.10 * dust) * (1.0 - 0.55 * body) : 0.0) +
                   c * w.w * dark * pool * 0.07;
        }
    }
    float a = dark * 0.93 * (1.0 - lit);
    vec3 shade = vec3(0.008, 0.010, 0.026);
    float shut = hush * smoothstep(0.38, 1.12, edge) * 0.80;
    a = a + shut * (1.0 - a);
    vec3 c = shade * a;
    if (beat > 0.004) {
        float e = smoothstep(0.55, 1.18, edge) * beat;
        c = mix(c, vec3(0.62, 0.012, 0.030), e * 0.62);
        a = mix(a, 1.0, e * 0.62);
    }
    if (abs(wind) > 0.05) {  // long thin streaks, a few of them close and fast
        float k = min(1.0, abs(wind) / 3.0), s = 0.0;
        for (int i = 0; i < 3; i++) {
            float n = float(i),
                  y = p.y / size.y * (30.0 + 17.0 * n) +
                      3.0 * noise(vec2(p.x / size.x * 1.7 - blown * (0.35 + 0.12 * n), n * 7.0)),
                  row = floor(y),
                  v = noise(vec2(p.x / size.y * (0.75 - 0.15 * n) -
                                     blown * (1.5 + 0.9 * n) * (0.8 + 0.4 * hash(vec2(row, n))) + row * 17.3,
                                 row * 3.1));
            s += smoothstep(0.74, 0.96, v) * smoothstep(0.5, 0.1, abs(fract(y) - 0.5)) * (0.5 + 0.25 * n);
        }
        c += vec3(0.80, 0.92, 1.0) * s * (0.10 + 0.24 * k);
    }
    if (flash > 0.01 && qt_TexCoord0.y < 0.55) {
        vec2 cell = p / 46.0, id = floor(cell);
        float b = floor(time * 7.0 + hash(id) * 7.0), on = step(1.0 - 0.020 * flash, hash(id + b * 0.173));
        vec2 u = fract(cell) - 0.5 - 0.5 * (vec2(hash(id + b), hash(id - b)) - 0.5);
        float star = exp(-dot(u, u) * 60.0) + 0.45 * exp(-abs(u.x) * 34.0 - abs(u.y) * 8.0) +
                     0.45 * exp(-abs(u.y) * 34.0 - abs(u.x) * 8.0);
        add += vec3(0.85, 0.92, 1.0) * star * on * (1.0 - fract(time * 7.0 + hash(id) * 7.0));
    }
    fragColor = vec4(min(c + add, vec3(1)), clamp(a, 0.0, 1.0)) * qt_Opacity;
}
