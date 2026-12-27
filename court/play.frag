#version 440
#extension GL_GOOGLE_include_directive : enable
// What moves on the court, painted over scene.frag's picture every frame: people, balls, their shadows and mirror
// images on the ground, the ring, the board, the net, fire, sparks, rain. Clear where there is nothing. Uniforms come
// from ui/qml/Court.qml.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float court;
    float detail;  // 0 plain, 1 or more: textures, mirror images
    float net;     // how far the net is swung: 1 just hit, 0 still
    float here;    // the spot to light up, -1 none
    float bent;    // how far the ring is bent down just now
    float buzz;    // the board's red edge: time is up
    float glow;    // how loud the hall is: flashes in the crowd
    vec4 mine;     // the lit spot's colour
    vec4 pop;      // sparks at the ring: s since, how many 0-1, golden 0-1
    mat4 cam;
    // four people: [x, z, facing, colour (-1 nobody)] and [knees bent, arms up (below 0: thrown up in joy), stride, off
    // the ground]
    mat4 pA;
    mat4 pB;
    // … [hit 0-1, burning 0-1, -, down on the knees 0-1] and [dribbling 0-1, the hand's height, flexing 0-1, who they
    // look like: 0 1 men, 2 3 women]
    mat4 pC;
    mat4 pD;
    // … [the stride's other half (it is a circle: this one ahead, the leg swings), weight on one side -1-1, head
    // turned, head up]
    mat4 pE;
    // twelve balls: x y z, colour (-1: no more of them, 8 plain orange, 9 gold, 0-3 the ghost of somebody else's, + 0.3
    // a gold one)
    mat4 bA;
    mat4 bB;
    mat4 bC;
    mat4 rA;
    mat4 rB;
    mat4 rC;  // … and rolled over, about x, about z, there 0-1
    // the dunker's hands, in their own directions: right, up from the floor, ahead; how much so
    vec4 armR;
    vec4 armL;
    vec4 legs;    // … left and right leg drawn up, leaning, and who it is (-1 nobody)
    float crack;  // the board has cracked: s since, below 0 whole
    // trails: from x y z, how strong (above 1: a fireball, that big); to x y z, 0 fire, 1 golden, 2-5 somebody's fire
    mat4 hA;
    mat4 hB;
    mat4 hC;
    mat4 hD;  // … four more
    mat4 xA;
    mat4 xB;  // four blasts: x y z, s since (-1 none); size, whose fire (4: two at once)
    // the people's joints, a column a person, from ui/qml/Joints.js: middle, chest, head; hips, knees, feet; shoulders,
    // elbows, hands; the way the hands and palms point; the thighs
    mat4 jPel;
    mat4 jChe;
    mat4 jHea;
    mat4 jHL;
    mat4 jHR;
    mat4 jKL;
    mat4 jKR;
    mat4 jFL;
    mat4 jFR;
    mat4 jSL;
    mat4 jSR;
    mat4 jEL;
    mat4 jER;
    mat4 jAL;
    mat4 jAR;
    mat4 jDL;
    mat4 jDR;
    mat4 jNL;
    mat4 jNR;
    mat4 jTL;
    mat4 jTR;
    float fury;  // how much the ring burns
    float rage;  // embers in the air
};

layout(binding = 1) uniform sampler2D names;    // the names for the shirts: four rows
layout(binding = 2) uniform sampler2D numbers;  // and the numbers, side by side
layout(binding = 3) uniform sampler2D crew;     // the players, painted by folk.frag
layout(binding = 4) uniform sampler2D crewFar;  // … and how far they are
#include "common.glsl"
vec4 acc = vec4(0);
vec2 UV;

void over(vec3 c, float a) { acc = acc * (1.0 - a) + vec4(tone(c, UV) * a, a); }

void add(vec3 c) { acc.rgb += c * (1.0 - 0.5 * acc.rgb); }

vec4 ball(int i) { return i < 4 ? bA[i] : i < 8 ? bB[i - 4] : bC[i - 8]; }

vec4 roll(int i) { return i < 4 ? rA[i] : i < 8 ? rB[i - 4] : rC[i - 8]; }

vec4 head(int i) { return i < 4 ? hA[i] : hC[i - 4]; }

vec4 tail(int i) { return i < 4 ? hB[i] : hD[i - 4]; }

bool ghost(float c) { return c < 3.6; }

vec3 glowOf(float w) {
    return w > 1.5   ? mix(hue(w - 2.0), vec3(1.0, 0.5, 0.2), 0.12)
           : w > 0.5 ? vec3(1.0, 0.66, 0.18)
                     : vec3(1.0, 0.32, 0.06);
}

// how fire looks, from its rim (0) to its heart (1), in the colours of the screen
vec3 heat(float k, float w) {
    vec3 lo = vec3(0.85, 0.07, 0.01), mid = vec3(1.0, 0.46, 0.05), hi = vec3(1.0, 0.90, 0.50);
    if (w > 1.5) {
        vec3 h = w > 5.5 ? vec3(1.0, 0.75, 0.55) : hue(w - 2.0);
        lo = h * h * 0.75;
        mid = mix(h, vec3(1), 0.10);
        hi = mix(h, vec3(1.0, 0.98, 0.90), 0.80);
    }
    return mix(mix(lo, mid, smoothstep(0.05, 0.45, k)), hi, smoothstep(0.45, 0.95, k));
}

float lick(vec2 q, float time) {
    return noise(q * vec2(1.0, 1.0) - vec2(0.0, time)) * 0.62 + noise(q * 2.3 - vec2(3.7, time * 1.8)) * 0.38;
}

void burn(float k, float w, float body) {
    float cover = smoothstep(0.0, 0.35, k) * body;
    acc = acc * (1.0 - cover * 0.6) + vec4(heat(k, w) * cover, cover * 0.6);
}

vec3 paint(float c) {
    return c > 8.5 ? vec3(1.0, 0.46, 0.035) : c > 7.5 ? vec3(0.90, 0.27, 0.04) : hue(floor(c)) * 0.95;
}

// ---- on the ground
float soft(vec3 p, vec3 c, float r) {
    vec3 q = c - p;
    float b = dot(q, SUN);
    if (b < 0.0)
        return 1.0;
    float d = sqrt(max(0.0, dot(q, q) - b * b));
    return mix(1.0, smoothstep(r * 0.55, r + 0.10 + b * 0.10, d), clamp(1.15 - b * 0.09, 0.25, 1.0));
}

float shade(vec3 p) {  // what stands in the light
    float s = 1.0;
    for (int i = 0; i < 12; i++) {
        vec4 b = ball(i);
        if (b.w < -0.5)
            break;
        vec2 e = p.xz - b.xz + SUN.xz * (b.y / SUN.y);
        if (dot(e, e) > 0.36 + 0.05 * b.y * b.y)
            continue;
        s *= mix(1.0, soft(p, b.xyz, BALL), (ghost(b.w) ? 0.16 : 0.75) * roll(i).w);
    }
    for (int i = 0; i < 4; i++) {
        vec4 a = pA[i];
        if (a.w < -0.5)
            continue;
        vec2 e = p.xz - a.xy + SUN.xz / SUN.y;
        if (dot(e, e) > 1.5)
            continue;
        float j = pB[i].w;
        vec3 f = vec3(a.x, j, a.y);
        vec2 w = vec2(cos(a.z), sin(a.z)) * 0.14;
        s *= soft(p, f + vec3(w.x, 0.10, w.y), 0.12) * soft(p, f + vec3(-w.x, 0.10, -w.y), 0.12) *
             soft(p, f + vec3(w.x * 0.8, 0.36, w.y * 0.8), 0.10) *
             soft(p, f + vec3(-w.x * 0.8, 0.36, -w.y * 0.8), 0.10) * soft(p, f + vec3(0, 0.62, 0), 0.17) *
             soft(p, f + vec3(0, 1.2, 0), 0.24) * soft(p, f + vec3(0, 1.68, 0), 0.13);
    }
    return s;
}

// the ray's way past a stretch of line: how far off, where on it, how far along the ray
vec3 past(vec3 o, vec3 d, vec3 a, vec3 b) {
    vec3 v = b - a, w = o - a;
    float B = dot(d, v), C = dot(v, v), D = dot(d, w), E = dot(v, w),
          u = clamp((E - B * D) / max(1e-5, C - B * B), 0.0, 1.0), s = u * B - D;
    return vec3(length(w + d * s - v * u), u, s);
}

void lake(vec3 p, float time, float t) {
    vec2 q = p.xz * 0.55;
    float n = noise(q + vec2(time * 0.10, time * 0.05)) * 0.6 + noise(q * 2.7 - vec2(time * 0.13, time * 0.09)) * 0.4,
          v = smoothstep(0.09, 0.0, abs(n - 0.5));
    add(vec3(1.0, 0.34, 0.05) * v * 0.26 * exp(-t * 0.045));
}

void floor_(vec3 o, vec3 d, float t, float px) {
    vec3 p = o + d * t;
    float r = length(p.xz), f = px * t / pow(max(abs(d.y), 0.02), 0.6), time = cam[2].w;
    if (r > 24.0) {
        if (K == 2 && r > 27.0) {
            float g = noise(p.xz * vec2(0.9, 2.6) + vec2(time * 0.35, time * 0.8)) *
                      noise(p.xz * vec2(2.1, 5.2) - vec2(time * 0.6, 0.0)),
                  az = atan(d.x, -d.z) + 0.55;
            add(vec3(1.0, 0.80, 0.55) * smoothstep(0.46, 0.66, g) * (0.10 + 0.55 * exp(-az * az * 9.0)) *
                smoothstep(27.0, 32.0, r));
        }
        if (K == 4 && r < 60.0)
            lake(p, time, t);
        return;
    }
    if (K == 4 && slab(p) > 0.0) {
        lake(p, time, t);
        return;
    }
    if (here > -0.5) {  // the spot to shoot from
        int i = int(here + 0.5);
        vec2 s = i == 0   ? vec2(-6.75, 0.2)
                 : i == 1 ? vec2(-5.5538, 4.6602)
                 : i == 2 ? vec2(0, 7.25)
                 : i == 3 ? vec2(5.5538, 4.6602)
                          : vec2(6.75, 0.2);
        float q = length(p.xz - s), beat = 0.5 + 0.5 * sin(time * 4.0);
        if (q < 1.5) {
            over(mine.rgb * 0.9, smoothstep(0.50 + f, 0.50 - f, q) * 0.55);
            over(mine.rgb * 1.3 + 0.12, clamp(stroke(q - 0.52, 0.035, f), 0.0, 1.0));
            add(mine.rgb * 0.42 * exp(-pow((q - 0.62 - beat * 0.25) * 9.0, 2.0)) * (1.0 - beat * 0.7));
        }
    }
    float lamps = K == 2 ? 0.92 : K == 1 ? 0.62 + 0.55 * exp(-r * r * 0.007) : 0.55 + 0.75 * exp(-r * r * 0.011);
    vec3 a = AMB * 1.4, k = KEY * 0.96 * lamps;
    float s = shade(p);
    if (s < 0.995) {
        float l = dot(a + k * s, vec3(0.33)) / dot(a + k, vec3(0.33));
        float v = pow(l, 1.0 / 2.2);
        acc = vec4(acc.rgb * v, 1.0 - (1.0 - acc.a) * v);
    }
    // what is mirrored: soft, stronger the flatter one looks
    if ((K == 1 || K == 3 || K == 4) && detail > 0.5 && r < 15.0) {
        float pool = K == 3   ? 0.30 + 0.55 * smoothstep(0.42, 0.66,
                                                         noise(p.xz * 0.55) * 0.65 + noise(p.xz * 1.9 + 7.0) * 0.35)
                     : K == 4 ? 0.34
                              : 0.42,
              w = pool * (0.16 + 0.84 * pow(1.0 - max(0.0, -d.y), 3.0)), grit = K == 3 ? 0.055 : 0.016;
        vec2 j =
            vec2(noise(p.xz * 6.0) + noise(p.xz * 17.0) - 1.0, noise(p.zx * 7.0 + 9.0) + noise(p.zx * 19.0) - 1.0) *
            grit;
        vec3 m = normalize(vec3(d.x + j.x, -d.y, d.z + j.y));
        float flat_ = max(1e-4, dot(m.xz, m.xz));
        for (int i = 0; i < 4; i++) {
            vec4 q = pA[i];
            if (q.w < -0.5)
                continue;
            vec2 to = q.xy - p.xz;
            float al = dot(to, m.xz);
            if (al < -0.5 || dot(to, to) - al * al / flat_ > 0.30)
                continue;
            vec3 h = past(p, m, vec3(q.x, pB[i].w + 0.1, q.y), vec3(q.x, pB[i].w + 1.72, q.y));
            if (h.z < 0.0)
                continue;
            float y = h.y * 1.62,
                  wide = mix(0.13, 0.21, smoothstep(0.5, 0.75, y)) * (1.0 - 0.45 * smoothstep(1.35, 1.5, y)),
                  e = (K == 3 ? 0.10 : 0.045) * (0.6 + h.z);
            vec3 k3 = y < 0.55   ? vec3(0.34, 0.18, 0.11)
                      : y < 0.95 ? hue(q.w) * 0.20
                      : y < 1.42 ? hue(q.w) * 0.8
                                 : vec3(0.36, 0.19, 0.11);
            over(k3 * (AMB + KEY * 0.45), smoothstep(wide + e, wide - e, h.x) * w * 1.25);
        }
        for (int i = 0; i < 12; i++) {
            vec4 b = ball(i);
            if (b.w < -0.5)
                break;
            vec3 q = p - b.xyz;
            float B = -dot(q, m), e = 0.03 + 0.03 * B;
            if (B < 0.0 || dot(q, q) - B * B > (BALL + e) * (BALL + e))
                continue;
            float far = length(q + m * B);
            over(paint(b.w) * (AMB + KEY * 0.5),
                 smoothstep(BALL + e, BALL - e, far) * w * (ghost(b.w) ? 0.45 : 1.2) * roll(i).w);
        }
        for (int i = 0; i < 8; i++) {
            vec4 h = head(i);
            if (h.w < 0.01)
                break;
            float e = length(cross(h.xyz - p, m));
            if (e > 1.6)
                continue;
            add(glowOf(tail(i).w) * exp(-e * e * 5.0 / max(1.0, h.w)) * min(h.w, 1.3) * w * 0.9);
        }
        float z = (-0.45 - p.z) / m.z;
        if (z > 0.0) {
            vec3 q = p + m * z;
            float e = 0.05 + 0.02 * z, edge = min(1.05 - abs(q.x), min(q.y - 2.93, 4.1 - q.y));
            over(vec3(0.75, 0.78, 0.9), smoothstep(-e, e, edge) * smoothstep(0.10 + e, 0.05 - e * 0.5, edge) * w * 0.8);
        }
        {
            vec3 q = vec3(0, RINGY, 0) - p;
            float u = q.y / max(m.y, 0.01);
            vec3 x = p + m * u;
            over(vec3(1.0, 0.17, 0.03), smoothstep(0.09, 0.0, abs(length(x.xz) - RING)) * w * 0.9);
        }
    }
    for (int i = 0; i < 8; i++) {
        vec4 h = head(i);
        if (h.w < 0.01)
            break;
        {
            float e = length(p - h.xyz);
            add(glowOf(tail(i).w) * h.w * 0.30 * exp(-e * 0.9));
        }
    }
    for (int i = 0; i < 4; i++) {
        if (xA[i].w >= 0.0) {
            float e = length(p - xA[i].xyz);
            add(glowOf(xB[i].y + 2.0) * xB[i].x * 0.9 * exp(-e * 0.8 - xA[i].w * 4.0));
        }
        if (pC[i].y > 0.01 && pA[i].w > -0.5) {
            float e = length(p.xz - pA[i].xy);
            add(glowOf(pA[i].w + 2.0) * pC[i].y * (0.30 + 0.06 * sin(time * 13.0 + float(i))) * exp(-e * 1.7));
        }
    }
    if (K == 4) {
        float beat = 0.8 + 0.2 * sin(time * 9.0) * sin(time * 5.3);
        for (int i = 0; i < 4; i++) {
            float e = length(p.xz - torch(i).xz);
            add(vec3(1.0, 0.36, 0.07) * 0.22 * beat * exp(-e * 0.8));
        }
    }
    if (K == 3)
        for (int l = 0; l < 2; l++) {
            vec2 g = p.xz * (l == 0 ? 2.6 : 3.7), id = floor(g);
            float h = hash(id + float(l) * 31.0), run = fract(time * (0.9 + 0.4 * h) + h * 7.0),
                  pick = hash(id + floor(time * (0.9 + 0.4 * h) + h * 7.0));
            if (pick > 0.22)
                continue;
            vec2 q = fract(g) - 0.5 - (vec2(hash(id + 3.1), hash(id + 5.7)) - 0.5) * 0.4;
            float e = abs(length(q) - run * 0.28);
            add(vec3(0.35, 0.42, 0.70) * smoothstep(0.045 + f * 2.0, 0.0, e) * (1.0 - run) * 0.45 *
                smoothstep(14.0, 7.0, t * 0.6));
        }
}

// ---- models: folk.vert and folk.frag have painted them already, once in colour and once as how far they are
float farOf(ivec2 at) {
    vec3 c = texelFetch(crewFar, clamp(at, ivec2(0), textureSize(crewFar, 0) - 1), 0).rgb;
    float s = dot(c, vec3(65536.0, 256.0, 1.0) * 255.0) / 16777215.0 * 80.0;
    return s > 0.0 ? s : FAR;
}

// how much of a dot is a player and how far that player is: what glows behind keeps a soft edge
float veil = 0.0, veilAt = 0.0;

void models(inout float t) {
    vec4 c = textureLod(crew, qt_TexCoord0, 0.0);
    if (c.a < 0.004)
        return;
    ivec2 at = ivec2(qt_TexCoord0 * vec2(textureSize(crewFar, 0)));
    float s = farOf(at);
    if (s >= FAR)  // the edge of somebody: as far as what is next to it
        s = min(min(min(farOf(at + ivec2(1, 0)), farOf(at - ivec2(1, 0))),
                    min(farOf(at + ivec2(0, 1)), farOf(at - ivec2(0, 1)))),
                min(min(farOf(at + ivec2(1, 1)), farOf(at - ivec2(1, 1))),
                    min(farOf(at + ivec2(1, -1)), farOf(at - ivec2(1, -1)))));
    if (s > t)
        return;
    acc = acc * (1.0 - c.a) + c;
    veil = c.a;
    veilAt = s;
    if (c.a > 0.5)
        t = s;
}

// ---- balls
void balls(vec3 o, vec3 d, inout float t, float px) {
    for (int i = 0; i < 12; i++) {
        vec4 b = ball(i);
        if (b.w < -0.5)
            break;
        vec4 r = roll(i);
        vec3 q = o - b.xyz;
        float B = dot(q, d), away = sqrt(max(0.0, dot(q, q) - B * B)),
              there = clamp((BALL - away) / (px * -B) + 0.5, 0.0, 1.0);
        if (B > 0.0 || there <= 0.0)
            continue;
        float s = -B - sqrt(max(0.0, BALL * BALL - away * away));
        if (s < 0.0 || s > t)
            continue;
        vec3 n = (q + d * s) / BALL, ax = vec3(r.y, 0, r.z),
             v = n * cos(r.x) + cross(ax, n) * sin(r.x) + ax * dot(ax, n) * (1.0 - cos(r.x)), sd = vec3(-ax.z, 0, ax.x);
        vec3 l = vec3(dot(v, ax), v.y, dot(v, sd));
        if (ghost(b.w)) {  // somebody else's: a shell of light, nothing to bump into
            float who = floor(b.w + 0.01), g2 = fract(b.w + 0.01), rim = 1.0 - max(0.0, -dot(n, d)),
                  f = px * s / BALL * 0.8, w = 0.022, beat = 0.90 + 0.10 * sin(cam[2].w * 6.0 + b.x * 3.0);
            vec3 h = hue(who), line = g2 > 0.2 ? vec3(1.0, 0.80, 0.25) : mix(h, vec3(1), 0.45);
            float seam = clamp(
                      max(max(stroke(l.x, w, f), stroke(l.y, w, f)), stroke(abs(l.z) - 0.62 + 0.18 * l.y * l.y, w, f)),
                      0.0, 1.0),
                  k = (0.16 + 0.62 * pow(rim, 1.8)) * beat;
            over(h * 0.75, k * r.w * there);
            add((h * (0.62 * pow(rim, 2.6) + 0.05) + line * seam * (0.24 + 0.30 * rim)) * beat * r.w * there);
            continue;
        }
        bool gold = b.w > 8.5;
        vec3 k = paint(b.w);
        float f = px * s / BALL * 0.8, w = 0.030;
        float seam = max(max(stroke(l.x, w, f), stroke(l.y, w, f)), stroke(abs(l.z) - 0.62 + 0.18 * l.y * l.y, w, f));
        if (detail > 0.5) {
            k *= 0.90 + 0.2 * noise(l.xy * 38.0 + l.z * 17.0);
            vec2 g = fract(vec2(atan(l.x, l.z) * 11.0, l.y * 17.0)) - 0.5;
            float fine = smoothstep(0.10, 0.03, f);
            k *= 1.0 - fine * 0.16 * smoothstep(0.16, 0.30, length(g));
        }
        vec3 col;
        if (gold) {
            vec3 m = reflect(d, n);
            float up = m.y * 0.5 + 0.5;
            k = mix(k, vec3(0.16, 0.07, 0.01), clamp(seam, 0.0, 1.0) * 0.9);
            col = k * (AMB * 0.8 + 0.22) +
                  k * (KEY * (0.35 * max(0.0, dot(n, SUN)) + 0.55 * smoothstep(0.35, 0.95, up))) +
                  vec3(1.0, 0.85, 0.5) *
                      (1.5 * pow(max(0.0, dot(m, SUN)), 40.0) + 0.35 * pow(1.0 - max(0.0, -dot(n, d)), 3.0)) *
                      (1.0 - clamp(seam, 0.0, 1.0) * 0.7);
        } else {
            k = mix(k, vec3(0.018), clamp(seam, 0.0, 1.0) * 0.92);
            col = lit(k, n, d, 0.22) + k * 0.10;
        }
        over(col, r.w * there);
        if (r.w * there > 0.5)
            t = s;
    }
}

// fire behind a ball of somebody who can't miss, and fire on its way to somebody; a golden shimmer behind the gold ball
void trails(vec3 o, vec3 d, float t) {
    float time = cam[2].w;
    for (int i = 0; i < 8; i++) {
        vec4 a = head(i);
        if (a.w < 0.01)
            break;
        vec4 b = tail(i);
        float big = max(1.0, a.w), k0 = min(1.0, a.w);
        vec3 h = past(o, d, a.xyz, b.xyz);
        if (h.z < 0.0 || h.z > t + 0.35 * big)
            continue;
        vec3 v = b.xyz - a.xyz, side = normalize(cross(d, v) + vec3(1e-4));
        float L = length(v), off = dot(o + d * h.z - a.xyz - v * h.y, side), r = mix(0.30, 0.10, h.y) * big;
        if (h.x > r * 2.6)
            continue;
        float n = lick(vec2(off * 9.0 / big + float(i) * 9.0, h.y * L * 5.0 / big), time * 11.0 / sqrt(big)),
              e = h.x / r;
        if (abs(b.w - 1.0) > 0.4) {
            float k = clamp(1.25 - e * (0.75 + 1.1 * h.y) - (1.0 - n) * (0.45 + 1.0 * h.y), 0.0, 1.0) * k0;
            // thin round the ball, so that it shows, and thicker behind it
            burn(k, b.w, big < 1.05 ? mix(0.42, 0.90, smoothstep(0.0, 0.30, h.y)) : 0.90);
            add(glowOf(b.w) * 0.24 * exp(-e * 1.3) * k0);
            if (big > 1.05) {
                float q = length(cross(a.xyz - o, d)) / (0.15 * big);
                add(mix(glowOf(b.w), vec3(1.0, 0.95, 0.85), 0.7) *
                    (smoothstep(0.85, 0.30, q) * 0.8 + 0.25 * exp(-q * q * 0.7)));
            }
        } else {
            float k = clamp(1.0 - e, 0.0, 1.0) * (1.0 - h.y);
            add(vec3(1.0, 0.72, 0.22) * k0 * (0.30 * k + 0.42 * k * k * n + 0.13 * exp(-e * 1.2)));
        }
    }
}

void auras(vec3 o, vec3 d, float t) {  // whoever is on fire
    float time = cam[2].w;
    for (int i = 0; i < 4; i++) {
        float A = pC[i].y;
        if (A < 0.02 || pA[i].w < -0.5)
            continue;
        vec3 f = vec3(pA[i].x, pB[i].w + 0.05, pA[i].y), h = past(o, d, f, f + vec3(0, 1.75, 0));
        if (h.z < 0.0 || h.z > t || h.x > 1.1)
            continue;
        float y = o.y + d.y * h.z - f.y, off = dot(o.xz + d.xz * h.z - f.xz, normalize(vec2(-d.z, d.x))),
              r = 0.40 - 0.10 * smoothstep(0.6, 1.7, y), e = max(0.0, abs(off) - 0.10) / r,
              n = lick(vec2(off * 7.5 + float(i) * 5.0, y * 2.6), time * 5.5);
        float k = clamp(1.05 - e * 0.95 - (1.0 - n) * (0.55 + 0.35 * y) - 0.9 * smoothstep(1.75, 2.5, y), 0.0, 1.0) * A;
        float seen = h.z > veilAt ? 1.0 - veil : 1.0;
        k *= seen;
        burn(k, pA[i].w + 2.0, 0.75);
        add(hue(pA[i].w) * 0.16 * A * seen * exp(-h.x * 3.2));
    }
}

// a fire that stands somewhere
void blaze(vec3 o, vec3 d, float t, vec3 at, float tall, float wide, float seed, float big) {
    float time = cam[2].w;
    vec3 h = past(o, d, at, at + vec3(0, tall, 0));
    if (h.z < 0.0 || h.z > t || h.x > wide * 4.0)
        return;
    float y = (o.y + d.y * h.z - at.y) / tall, off = dot(o.xz + d.xz * h.z - at.xz, normalize(vec2(-d.z, d.x))) / wide;
    float n = lick(vec2(off * 1.5 + seed, y * 2.4), time * 3.6 + seed),
          e = abs(off + 0.35 * (noise(vec2(seed, y * 1.5 - time * 2.4)) - 0.5) * y);
    float k = clamp(1.25 - e * (0.75 + 0.9 * max(y, 0.0)) - (1.0 - n) * (0.35 + 0.9 * max(y, 0.0)) -
                        max(0.0, -y) * 6.0 - 0.8 * smoothstep(0.7, 1.4, y),
                    0.0, 1.0) *
              big;
    burn(k, 0.0, 0.92);
    add(vec3(1.0, 0.30, 0.05) * 0.26 * exp(-h.x / wide * 0.9) * big);
}

void burning(vec3 o, vec3 d, float t) {  // the ring on fire
    if (fury < 0.02)
        return;
    float A = dot(d.xz, d.xz), B = dot(o.xz, d.xz), h = B * B - A * (dot(o.xz, o.xz) - RING * RING), time = cam[2].w;
    {
        vec3 q = vec3(0, RINGY + 0.1, 0) - o;
        float s = dot(q, d), e = length(q - d * s);
        if (s > 0.0 && s < t + 1.0)
            add(vec3(1.0, 0.30, 0.05) * fury * 0.24 * exp(-e * 2.4));
    }
    if (h <= 0.0)
        return;
    h = sqrt(h);
    for (int k = 0; k < 2; k++) {
        float s = (-B + (k == 0 ? h : -h)) / A, y = o.y + d.y * s - RINGY;
        if (s < 0.0 || s > t + 0.05 || y < -0.05 || y > 0.9)
            continue;
        vec2 p = (o.xz + d.xz * s) / RING;
        float tall = 0.12 + 0.42 * fury, n = lick(p * 2.1 + vec2(0, y * 4.0), time * 4.2), v = y / tall;
        burn(clamp(1.0 - v * 0.85 - (1.0 - n) * 0.95 + 0.25 * smoothstep(0.0, -0.05, y), 0.0, 1.0) *
                 min(1.0, 0.45 + fury) * smoothstep(0.0, 0.14, h),
             0.0, k == 0 ? 0.7 : 0.9);
    }
}

void blasts(vec3 o, vec3 d, float t, float px) {
    for (int i = 0; i < 4; i++) {
        vec4 a = xA[i], b = xB[i];
        if (a.w < 0.0)
            break;
        if (a.w > 1.7)
            continue;
        vec3 v = a.xyz - o;
        float s = dot(v, d), T = a.w, S = b.x;
        vec3 w = d * s - v;
        float e = length(w);
        if (s < 0.0 || s > t + 0.8 || e > S * 3.4)
            continue;
        vec2 z = vec2(dot(w, cam[1].xyz), dot(w, cam[2].xyz));
        float R = S * (0.30 + 0.95 * (1.0 - exp(-T * 7.0))), fl = b.y + 2.0;
        float n = lick(z / R * 2.6 + vec2(float(i) * 7.0 + b.z, 0.0), T * 3.0), die = 1.0 - smoothstep(0.15, 0.85, T),
              k = clamp((1.35 - e / R * 1.05 - (1.0 - n) * (0.45 + 1.5 * T)) * die, 0.0, 1.0);
        over(vec3(0.035, 0.026, 0.026), clamp(0.75 * smoothstep(1.25, 0.3, e / (R * 1.15)) * smoothstep(0.10, 0.35, T) *
                                                  (1.0 - smoothstep(0.5, 1.6, T)) * (0.4 + n) * smoothstep(1.5, 5.0, s),
                                              0.0, 0.7));
        burn(k, fl, 0.95);
        add(mix(glowOf(fl), vec3(1.0, 0.95, 0.85), 0.6) * exp(-e * e / (S * S) * 2.2) * exp(-T * 13.0));
        add(glowOf(fl) * 0.45 * exp(-e / S * 1.6) * exp(-T * 4.0));
        float rr = S * 2.7 * (1.0 - exp(-T * 5.0));
        add(mix(glowOf(fl), vec3(1), 0.35) * smoothstep(0.11 * S, 0.0, abs(e - rr)) * exp(-T * 6.0) * 0.75);
        for (int j = 0; j < 14; j++) {
            float g = float(j), h1 = hash(vec2(g, b.z + 1.0)), h2 = hash(vec2(g, b.z + 7.0)),
                  h3 = hash(vec2(g, b.z + 13.0)), an = g * 2.39996 + h1;
            vec3 q =
                a.xyz +
                (vec3(cos(an) * (1.4 + 2.6 * h1), 0.8 + 3.4 * h2, sin(an) * (1.4 + 2.6 * h1)) * T * (1.0 - 0.28 * T) -
                 vec3(0, 3.6 * T * T, 0)) *
                    (0.55 + 0.45 * S) -
                o;
            float u = dot(q, d), c = length(q - d * u), r = max(0.020 * (1.0 - T * 0.5), px * u);
            add(mix(glowOf(fl), vec3(1.0, 0.85, 0.5), h3 * 0.7) *
                (smoothstep(r * 1.7, r * 0.4, c) + 0.14 * exp(-c * 20.0)) * max(0.0, 1.0 - T / (0.6 + 0.8 * h3)));
        }
    }
}

void embers(float px) {  // glowing dust on its way up
    float R = max(rage, K == 4 ? 0.28 : 0.0), time = cam[2].w;
    if (R < 0.02)
        return;
    for (int l = 0; l < 3; l++) {
        float fl = float(l), k = 5.0 + 4.0 * fl;
        vec2 q = vec2(UV.x * cam[1].w, UV.y) * k;
        q.y -= time * (1.5 + 0.7 * fl);
        q.x += 0.5 * sin(q.y * 0.6 + fl * 2.0);
        vec2 id = floor(q);
        float h = hash(id + fl * 17.0);
        if (h > 0.42 * R + 0.06)
            continue;
        vec2 c = fract(q) - 0.5 - (vec2(hash(id + 3.0), hash(id + 9.0)) - 0.5) * 0.6;
        float e = length(c * vec2(1.0, 0.75)), f = px / cam[0].w * cam[1].w * k;
        add(mix(vec3(1.0, 0.25, 0.03), vec3(1.0, 0.75, 0.30), hash(id + 5.0)) *
            (smoothstep(0.045 + f, 0.012, e) + 0.20 * exp(-e * 14.0)) * (0.55 + 0.45 * sin(time * 7.0 + h * 90.0)) *
            (0.9 - 0.2 * fl));
    }
}

void mountain(vec3 d, float t) {  // the volcano at work: scene.frag has painted it, here it throws fire
    if (t < FAR * 0.5 || d.y < 0.0)
        return;
    float time = cam[2].w;
    vec2 z = vec2(atan(d.x, -d.z) - PEAK.x, d.y - PEAK.y);
    if (abs(z.x) > 0.5 || z.y < -0.15)
        return;
    float beat = 0.7 + 0.3 * sin(time * 2.1) * sin(time * 3.7);
    add(vec3(1.0, 0.30, 0.05) * 0.42 * beat * exp(-length(z * vec2(1.0, 0.8)) * 14.0));
    if (z.y < -0.01)
        return;
    for (int i = 0; i < 12; i++) {
        float g = float(i), c = time * 0.42 + g * 0.0833 * 5.0, T = fract(c), h = hash(vec2(g, floor(c))),
              h2 = hash(vec2(g + 40.0, floor(c)));
        vec2 q = vec2((h - 0.5) * 0.36 * T, (0.30 + 0.22 * h2) * T - 0.42 * T * T);
        float e = length(z - q);
        add(mix(vec3(1.0, 0.35, 0.05), vec3(1.0, 0.80, 0.35), h2) *
            (smoothstep(0.0055, 0.0015, e) + 0.35 * exp(-e * 130.0)) * (1.0 - T));
    }
}

void sparks(vec3 o, vec3 d, float px) {
    if (pop.x > 1.1 || pop.y < 0.01)
        return;
    vec3 c = vec3(0, RINGY - 0.35, 0);
    if (length(cross(c - o, d)) > 3.2)
        return;
    float T = pop.x, n = 8.0 + 20.0 * pop.y;
    for (int i = 0; i < 28; i++) {
        float k = float(i);
        if (k >= n)
            break;
        float a = k * 2.39996 + hash(vec2(k, 1.0)), h = hash(vec2(k, 7.0)), g = hash(vec2(k, 13.0));
        vec3 v = vec3(cos(a) * (0.7 + 1.9 * h), 0.6 + 2.6 * g, sin(a) * (0.7 + 1.9 * h)),
             p = c + v * T * (1.0 - 0.25 * T) - vec3(0, 4.2 * T * T, 0), q = p - o;
        float s = dot(q, d), e = length(q - d * s), r = max(0.016 * (1.0 - T * 0.6), px * s);
        add(mix(vec3(1.0, 0.50, 0.14), vec3(1.0, 0.82, 0.35), max(pop.z, h * 0.6)) *
            (smoothstep(r * 1.6, r * 0.4, e) + 0.16 * exp(-e * 22.0)) * max(0.0, 1.0 - T / (0.55 + 0.5 * g)));
    }
}

// ---- the hoop
void ring(vec3 o, vec3 d, inout float t, float px) {
    vec3 n, c;
    if (box(o, d, vec3(-0.09, 2.99, -0.45), vec3(0.09, 3.07, -0.30), t, n))
        over(lit(vec3(0.90, 0.13, 0.03), n, d, 0.3), 1.0);
    vec3 q = o - vec3(0, RINGY, 0);
    float B = dot(q, d), h = B * B - dot(q, q) + 0.40 * 0.40;
    if (h <= 0.0)
        return;
    float s = -B - sqrt(h), e = min(t, -B + sqrt(h)), near = 9.0;
    vec3 col = vec3(0);
    for (int k = 0; k < 32 && s < e; k++) {
        vec3 p = q + d * s;
        p.y += bent * (p.z + RING);
        vec2 w = vec2(length(p.xz) - RING, p.y);
        float g = length(w) - 0.021;
        if (g / s < near) {
            near = g / s;
            n = normalize(vec3(p.x / length(p.xz) * w.x, w.y, p.z / length(p.xz) * w.x));
            col = lit(vec3(1.0, 0.17, 0.03), n, d, 0.5) + (K == 4   ? vec3(1.6, 0.30, 0.04)
                                                           : K == 3 ? vec3(1.3, 0.22, 0.04)
                                                                    : vec3(0.25, 0.03, 0.0));
        }
        if (g < 0.0008) {
            t = s;
            near = 0.0;
            break;
        }
        s += g * 0.97;
    }
    over(col, clamp(1.0 - near / px, 0.0, 1.0));
}

float mesh(vec3 p, float px) {  // is there string here
    float k = (RINGY - p.y) / 0.55, a = atan(p.x, p.z) / 6.2831853 * 12.0, v = k * 3.6, f = px * 6.0;
    vec2 g = vec2(abs(fract(a + v * 0.5) - 0.5), abs(fract(a - v * 0.5) - 0.5));
    return max(stroke(min(g.x, g.y), 0.035, f * 1.2), smoothstep(0.13, 0.09, length(g)) * 0.9);
}

void glass(vec3 o, vec3 d, float t, float px) {
    float s = (-0.45 - o.z) / d.z;
    vec3 p = o + d * s;  // the board
    float f = px * s / max(0.1, abs(d.z)), e = min(1.05 - abs(p.x), min(p.y - 2.93, 4.1 - p.y));
    vec3 line = K == 4   ? vec3(2.2, 0.42, 0.06)
                : K == 3 ? vec3(0.35, 1.5, 2.0)
                : K == 2 ? vec3(0.80, 0.16, 0.07)
                         : vec3(0.95);
    if (s > 0.0 && s < t && e > -f && abs(d.z) > 0.02) {
        float sq = max(abs(p.x) - 0.36, abs(p.y - 3.45) - 0.27), edge = clamp(e / f + 0.5, 0.0, 1.0),
              w = clamp(max(smoothstep(0.055 + f, 0.055 - f, e), stroke(sq, 0.026, f)), 0.0, 1.0),
              sheen = smoothstep(0.42, 0.46, fract(p.x * 0.30 + p.y * 0.45 + 0.1)) *
                      smoothstep(0.80, 0.70, fract(p.x * 0.30 + p.y * 0.45 + 0.1));
        // cracked from the middle: rays, and rings between them
        over(K == 2 ? vec3(0.85, 0.95, 1.05) : vec3(0.34, 0.36, 0.55), (0.18 + 0.12 * sheen) * edge);
        over(line, w * 0.95 * edge);
        if (crack > -0.5) {
            vec2 q = p.xy - vec2(0.06, 3.22);
            float R1 = length(q), a = atan(q.y, q.x) / 6.2831853 * 13.0, id = floor(a), w1 = hash(vec2(id, 3.0)),
                  w2 = hash(vec2(id + 1.0, 3.0)), at = fract(a), run = smoothstep(0.0, 0.12, crack) * 1.9;
            float ray = abs(at - 0.5 - (w1 - 0.5) * 0.5 - 0.10 * sin(R1 * 14.0 + id)) * R1 * 6.28 / 13.0, rings = 9.0;
            for (int i = 0; i < 4; i++)
                rings = min(rings, abs(R1 - (0.10 + 0.19 * float(i)) * (0.8 + 0.45 * hash(vec2(id, float(i) + 9.0))) -
                                       0.03 * (at - 0.5)));
            float l =
                max(stroke(ray, 0.0035, f), stroke(rings, 0.0025, f) * step(0.35, hash(vec2(id, floor(R1 * 5.0))))) *
                step(R1, run);
            over(vec3(1.3), clamp(l, 0.0, 1.0) * edge * 0.9);
            over(vec3(0.75, 0.80, 0.95), 0.12 * edge * step(0.55, hash(vec2(id, floor(R1 * 5.3)))) * step(R1, run));
        }
        if (buzz > 0.01) {
            over(vec3(2.6, 0.06, 0.03), smoothstep(0.10 + f, 0.10 - f, e) * edge * buzz);
            add(vec3(1.0, 0.05, 0.02) * 0.35 * buzz * exp(-e * 5.0) * edge);
        }
    } else {
        float u = t;
        vec3 n;
        if (box(o, d, vec3(-1.05, 2.93, -0.50), vec3(1.05, 4.1, -0.45), u, n))
            over(vec3(0.75, 0.78, 0.9), 0.75);
    }
    // the net: a cone of string, seen from outside and through
    float time = cam[2].w, lift = net * 0.13 * (0.6 + 0.4 * sin(time * 22.0)), len = 0.55 - lift,
          sl = (0.115 - net * 0.07 * sin(time * 17.0)) / len, r0 = 0.30;
    vec3 q = o - vec3(0, RINGY, 0);
    q.y += bent * RING;
    float A = dot(d.xz, d.xz) - sl * sl * d.y * d.y, B = dot(q.xz, d.xz) - sl * d.y * (r0 + sl * q.y),
          C = dot(q.xz, q.xz) - (r0 + sl * q.y) * (r0 + sl * q.y), h = B * B - A * C;
    if (h > 0.0) {
        h = sqrt(h);
        for (int k = 0; k < 2; k++) {
            float u = (-B + (k == 0 ? h : -h)) / A;
            vec3 w = q + d * u;
            if (u > 0.0 && u < t && w.y < 0.0 && w.y > -len) {
                float m = mesh(vec3(w.x, RINGY + w.y * 0.55 / len, w.z), px * u);
                over((K == 3   ? vec3(0.70, 0.80, 1.05)
                      : K == 2 ? vec3(0.03, 0.09, 0.26)
                               : vec3(0.92, 0.92, 0.98)) *
                         (k == 0 ? 0.62 : 1.0),
                     m * (k == 0 ? 0.6 : 0.95));
            }
        }
    }
}

// ---- lights and weather
void lights(vec3 o, vec3 d, float t) {  // at Christmas: along the fence, and on the tree
    if (cam[3].w < 0.5 || K == 2 || K == 4)
        return;
    float time = cam[2].w;
    if (K != 1)
        for (int k = 0; k < 4; k++) {
            float s = k == 0 ? (-6.0 - o.z) / d.z : k == 3 ? (19.0 - o.z) / d.z : ((k == 1 ? -18.0 : 18.0) - o.x) / d.x;
            if (s < 0.0 || s > t)
                continue;
            vec3 p = o + d * s;
            bool along = k == 0 || k == 3;
            float u = along ? p.x : p.z;
            if (p.y < 3.1 || p.y > 4.6 || (along ? abs(p.x) > 18.0 : p.z < -6.0 || p.z > 19.0))
                continue;
            float g = u / 0.5, id = floor(g), x = (id + 0.5) * 0.5,
                  sag = 3.95 - 0.42 * (1.0 - pow(fract(x / 3.5 + 0.5) * 2.0 - 1.0, 2.0)),
                  e = length(vec2(u - x, p.y - sag));
            int w = int(mod(id, 4.0));
            vec3 l = w == 0   ? vec3(1.0, 0.18, 0.12)
                     : w == 1 ? vec3(1.0, 0.70, 0.15)
                     : w == 2 ? vec3(0.15, 1.0, 0.30)
                              : vec3(0.25, 0.50, 1.0);
            float on = 0.55 + 0.45 * sin(time * 2.5 + id * 1.9);
            add(l * on * (smoothstep(0.07, 0.03, e) * 0.95 + 0.26 * exp(-e * e * 75.0)));
        }
    vec2 a = vec2(-8.6, -4.3), to = a - o.xz, l = normalize(to);
    float s = dot(to, l) / dot(d.xz, l);
    if (s < 0.0 || s > t)
        return;
    vec3 p = o + d * s;
    vec2 z = vec2(dot(p.xz - a, vec2(-l.y, l.x)), p.y - 0.45);
    if (abs(z.x) > 1.9 || z.y > 5.2 || z.y < 0.0)
        return;
    float star = length(z - vec2(0, 4.12));
    add(vec3(1.0, 0.85, 0.35) *
        (smoothstep(0.17, 0.06, star * (1.0 + 0.45 * cos(5.0 * atan(z.x, z.y - 4.12)))) + 0.35 * exp(-star * 4.0)));
    vec2 g = vec2((z.x + z.y * 0.35) / 0.34, z.y / 0.36), id = floor(g);
    g = (fract(g) - 0.5 - (vec2(hash(id), hash(id + 4.0)) - 0.5) * 0.5) * 0.35;
    float y = z.y / 4.05, h = hash(id + 9.0);
    if (y > 0.97 || abs(z.x) > 1.12 * (1.0 - y) || h < 0.3)
        return;
    vec3 k = h < 0.48   ? vec3(1.0, 0.2, 0.12)
             : h < 0.66 ? vec3(1.0, 0.75, 0.2)
             : h < 0.83 ? vec3(0.25, 0.55, 1.0)
                        : vec3(0.95, 0.35, 0.9);
    float e = length(g);
    add(k * (0.6 + 0.4 * sin(time * 3.0 + h * 60.0)) * (smoothstep(0.055, 0.02, e) + 0.3 * exp(-e * e * 160.0)));
}

void main() {
    setup();
    UV = vec2(qt_TexCoord0.x * 2.0 - 1.0, 1.0 - qt_TexCoord0.y * 2.0);
    float px = abs(dFdx(UV.x)) * cam[0].w, time = cam[2].w, t = FAR;
    vec3 n, o = cam[0].xyz, d = normalize(cam[3].xyz + (cam[1].xyz * UV.x + cam[2].xyz * UV.y / cam[1].w) * cam[0].w);
    float w = post(o, d, t, n), s = -o.y / d.y;
    if (d.y < -0.0005 && s < t && s < 400.0) {
        t = s;
        floor_(o, d, s, px);
    }
    lights(o, d, t);
    if (K == 1 && glow > 0.01 && d.y > -0.12 && d.y < 0.30 && w < 0.5) {
        vec2 g = vec2(atan(d.x, -d.z) * 34.0, d.y * 40.0), id = floor(g);
        float b = floor(time * 9.0 + hash(id) * 9.0);
        if (hash(id + b * 0.37) > 1.0 - 0.035 * glow) {
            float e = length(fract(g) - 0.5);
            add(vec3(0.95, 0.97, 1.0) * (smoothstep(0.12, 0.02, e) + 0.4 * exp(-e * 9.0)) * smoothstep(0.5, 0.35, e) *
                (1.0 - fract(time * 9.0 + hash(id) * 9.0)));
        }
    }
    if (K == 4) {
        mountain(d, t);
        for (int i = 0; i < 4; i++) {
            vec3 q = torch(i);
            if (box(o, d, vec3(q.x - 0.34, 0, q.z - 0.34), vec3(q.x + 0.34, q.y, q.z + 0.34), t, n)) {
                acc *= 0.0;
            }
            blaze(o, d, t, q + vec3(0, 0.05, 0), 1.15, 0.27, float(i) * 7.0, 1.0);
        }
    }
    ring(o, d, t, px);
    float behind = t;
    models(t);
    auras(o, d, behind);
    balls(o, d, t, px);
    glass(o, d, t, px);
    burning(o, d, t);
    trails(o, d, t);
    blasts(o, d, t, px);
    sparks(o, d, px);
    embers(px);
    if (K == 3)
        for (int l = 0; l < 3; l++) {
            float fl = float(l), k = 26.0 + 16.0 * fl;
            vec2 q = vec2(UV.x * cam[1].w + UV.y * 0.05, UV.y) * k;
            float col = floor(q.x), h = hash(vec2(col, fl)), y = q.y * 0.045 + time * (2.1 + h) + h * 17.0,
                  id = floor(y);
            if (hash(vec2(col, id + fl * 9.0)) > 0.42)
                continue;
            float x = abs(fract(q.x) - 0.5 - (h - 0.5) * 0.6), f = px * k / cam[0].w * cam[1].w;
            add(vec3(0.42, 0.50, 0.78) * stroke(x, 0.018, f) * smoothstep(0.0, 0.28, fract(y)) *
                smoothstep(0.62, 0.30, fract(y)) * (0.42 - 0.09 * fl));
        }
    acc.rgb = clamp(acc.rgb, 0.0, 1.0);
    acc.a = clamp(acc.a, 0.0, 1.0);
    fragColor = acc * qt_Opacity;
}
