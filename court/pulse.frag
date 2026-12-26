#version 440
// The line of a heart (ui/qml/FreeThrows.qml): the last beats, the newest on the right.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float since;  // ms since the last beat
    float every;  // ms from one to the next
    vec4 size;    // width, height, ms from one end to the other
    vec4 color;
};

float hump(float t, float at, float wide) {
    float k = (t - at) / wide;
    return exp(-k * k);
}

float line(float t) {
    return 0.10 * hump(t, -150.0, 34.0) - 0.13 * hump(t, -26.0, 11.0) + 0.95 * hump(t, 0.0, 13.0) -
           0.30 * hump(t, 28.0, 13.0) + 0.17 * hump(t, 175.0, 46.0);
}

float height(float x) {
    float t = since - (1.0 - x) * size.z, k = floor((t + every * 0.4) / every);
    return 0.68 - 0.58 * line(t - k * every);
}

void main() {
    vec2 p = qt_TexCoord0 * size.xy;
    float d = 1e9, x0 = p.x - 3.0;
    vec2 a = vec2(x0, height(x0 / size.x) * size.y);
    for (int i = 1; i <= 8; i++) {
        float x = x0 + 0.75 * float(i);
        vec2 b = vec2(x, height(x / size.x) * size.y), ab = b - a, ap = p - a;
        d = min(d, length(ap - ab * clamp(dot(ap, ab) / dot(ab, ab), 0.0, 1.0)));
        a = b;
    }
    float k = smoothstep(1.7, 0.7, d) + 0.30 * exp(-d * 0.35), fade = smoothstep(0.0, 0.35, qt_TexCoord0.x);
    fragColor = vec4(color.rgb, 1.0) * min(1.0, k) * fade * qt_Opacity;
}
