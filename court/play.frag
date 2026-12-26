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

layout(binding = 1) uniform sampler2D names;  // the names for the shirts: four rows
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

// ---- people: joined up from round-ended limbs, z the way they face
int LOOK;
float W;
int WHO;
#define pel jPel[WHO].xyz
#define che jChe[WHO].xyz
#define hea jHea[WHO].xyz
#define hL jHL[WHO].xyz
#define hR jHR[WHO].xyz
#define kL jKL[WHO].xyz
#define kR jKR[WHO].xyz
#define fL jFL[WHO].xyz
#define fR jFR[WHO].xyz
#define sL jSL[WHO].xyz
#define sR jSR[WHO].xyz
#define eL jEL[WHO].xyz
#define eR jER[WHO].xyz
#define aL jAL[WHO].xyz
#define aR jAR[WHO].xyz
#define dL jDL[WHO].xyz
#define dR jDR[WHO].xyz
#define nL jNL[WHO].xyz
#define nR jNR[WHO].xyz
#define tL jTL[WHO].xyz
#define tR jTR[WHO].xyz
#define LEGS jPel[WHO].w                 // nothing of the legs is above this
#define rL vec2(jKL[WHO].w, jKR[WHO].w)  // the feet, tipped: cos, sin, toes down
#define rR vec2(jFL[WHO].w, jFR[WHO].w)

float limb(vec3 p, vec3 a, vec3 b, float r, float s) {
    vec3 q = p - a, w = b - a;
    float h = clamp(dot(q, w) / dot(w, w), 0.0, 1.0);
    return length(q - w * h) - mix(r, s, h);
}

float smin(float a, float b, float k) {
    float h = max(k - abs(a - b), 0.0) / k;
    return min(a, b) - h * h * k * 0.25;
}

const float HS = 1.16;  // heads and hands are a little larger than life

// a limb with a muscle, a third of the way down
float meat(vec3 p, vec3 a, vec3 b, float r, float s, float more) {
    vec3 q = p - a, w = b - a;
    float h = clamp(dot(q, w) / dot(w, w), 0.0, 1.0);
    return length(q - w * h) - mix(r, s, h) - more * h * (1.0 - h) * (1.0 - h) * 6.75;
}

float arm(vec3 p, vec3 s, vec3 e, vec3 a, float th) {
    return smin(meat(p, s, e, 0.066 * th, 0.043 * th, 0.007 * th), meat(p, e, a, 0.044 * th, 0.029 * th, 0.011 * th),
                0.02);
}

float hand(vec3 p, vec3 a, vec3 d, vec3 n) {
    vec3 q = p - a;
    float far = length(q - d * 0.075);
    if (far > 0.18)
        return far - 0.10;
    vec3 z = vec3(dot(q, n), dot(q, d), dot(q, cross(d, n))) / 1.12;
    float palm = length(max(abs(z - vec3(0, 0.045, 0)) - vec3(0.004, 0.030, 0.020), 0.0)) - 0.017,
          curl = z.x + (z.y - 0.07) * 0.22 * sign(-a.x),
          row = z.z - 0.0165 * (clamp(floor(z.z / 0.0165 + 2.0), 0.0, 3.0) - 1.5),
          tip = 0.126 - 0.010 * abs(z.z) / 0.025;
    float fingers = length(vec3(curl, z.y - clamp(z.y, 0.078, tip), row)) - 0.0098,
          thumb = limb(z, vec3(0, 0.020, 0.024), vec3(0, 0.074, 0.050), 0.014, 0.0105);
    return smin(smin(palm, fingers, 0.012), thumb, 0.014) * 1.12;
}

float leg(vec3 p, vec3 h, vec3 k, vec3 f, float th) {
    vec3 b = f + vec3(0, 0.03, -0.02);
    float t = clamp((k.y - p.y) / max(0.05, k.y - b.y), 0.0, 1.0);
    return smin(limb(p, mix(h, k, 0.45), k, 0.082 * th, 0.056 * th),
                meat(p + vec3(0, 0, 0.014 * t * (1.0 - t) * 4.0), k, b, 0.053 * th, 0.035, 0.016 * th), 0.03);
}

vec3 foot(vec3 p, bool left) {
    vec3 q = p - (left ? fL : fR);
    vec2 r = left ? rL : rR;
    return vec3(q.x, r.x * q.y + r.y * q.z, r.x * q.z - r.y * q.y);
}

// the head turned and nodded
vec3 headed(vec3 p) {
    vec3 q = (p - hea) / HS;
    float cy = jChe[WHO].w, sy = jHea[WHO].w, cp = jHL[WHO].w, sp = jHR[WHO].w;
    return vec3(q.x * cy - q.z * sy, -q.x * sy * sp + q.y * cp - q.z * cy * sp,
                q.x * sy * cp + q.y * sp + q.z * cy * cp);
}

float shoe_(vec3 p, float x) {
    const vec3 f = vec3(0);
    float up = smin(limb(p, f + vec3(0, -0.030, -0.052), f + vec3(x, -0.040, 0.132), 0.060, 0.047),
                    limb(p, f + vec3(0, 0, -0.030), f + vec3(0, 0.082, -0.030), 0.054, 0.052), 0.03);
    vec2 q = p.xz - f.xz - vec2(0, -0.050), w = vec2(x, 0.188);
    float h = clamp(dot(q, w) / dot(w, w), 0.0, 1.0);
    return min(up, max(length(q - w * h) - mix(0.064, 0.056, h), abs(p.y - f.y + 0.076) - 0.015));
}

// which parts this ray can meet at all: 1 trunk, 2 head, 4 and 8 the arms, 16 and 32 the legs. The rest isn't even
// asked for: most rays pass one or two
int PARTS;

float body(vec3 p, out float m) {  // what is far from here is only kept at arm's length
    float skin = 9.0, pad = 9.0, shoe = 9.0, hair = 9.0, shorts = 9.0, th = 1.05 - 0.19 * W, l = length(p - eL),
          r = length(p - eR);
    if ((PARTS & 4) != 0) {
        if (l < 0.62)
            skin = min(arm(p, sL, eL, aL, th), hand(p, aL, dL, nL));
        else
            skin = l - 0.47;
    }
    if ((PARTS & 8) != 0) {
        if (r < 0.62)
            skin = min(skin, min(arm(p, sR, eR, aR, th), hand(p, aR, dR, nR)));
        else
            skin = min(skin, r - 0.47);
    }
    float trunk = 9.0;
    if ((PARTS & 1) != 0) {
        vec3 e = vec3(p.x * 0.76, p.y, p.z * 1.20);
        trunk = limb(e, vec3(pel.x * 0.76, pel.y, pel.z), vec3(che.x * 0.76, che.y - 0.03, che.z), 0.136 - 0.004 * W,
                     0.158 - 0.024 * W);
        trunk = smin(
            trunk,
            limb(p, sL + vec3(0.036, -0.012, 0), sR + vec3(-0.036, -0.012, 0), 0.080 - 0.012 * W, 0.080 - 0.012 * W),
            0.10);
        vec3 z = vec3(abs(p.x - che.x), p.yz - che.yz);
        trunk = smin(
            trunk,
            length((z - (W > 0.5 ? vec3(0.060, -0.050, 0.074) : vec3(0.070, -0.010, 0.062))) * vec3(1.0, 1.05, 1.0)) -
                (W > 0.5 ? 0.066 : 0.074),
            0.07);
        float waist = p.y - mix(pel.y, che.y, 0.40), hem = p.y - pel.y + 0.060;
        trunk += (0.004 + 0.015 * W) * exp(-waist * waist * 90.0) - 0.024 * smoothstep(0.14, 0.0, hem);
        if (detail > 0.5 && trunk < 0.02)
            trunk += 0.0022 * sin(p.y * 58.0 + 2.2 * sin(p.x * 19.0) + p.z * 14.0) * smoothstep(0.20, 0.02, abs(waist));
        trunk = max(trunk, -hem);
    }
    if ((PARTS & 49) == 0) {
    } else if (p.y < LEGS + 0.10) {
        // tucked in under the shirt
        float slack = 0.004 * W;
        shorts = smin(limb(vec3(pel.x + (p.x - pel.x) * 0.82, p.y, p.z * 1.02), pel + vec3(0, 0.03, 0),
                           pel - vec3(0, 0.03, 0), 0.100 + slack, 0.102 + slack),
                      min(max(limb(p, hL, kL, 0.082 + slack, 0.116), dot(p - mix(hL, kL, 0.76), tL)),
                          max(limb(p, hR, kR, 0.082 + slack, 0.116), dot(p - mix(hR, kR, 0.76), tR))),
                      0.05) +
                 0.022 * smoothstep(-0.055, 0.02, p.y - pel.y);
        // the nearer leg; the other one can't be nearer than this
        if ((PARTS & 48) != 0) {
            int two = PARTS & 48;
            bool left = two == 48 ? dot(p - (kL + kR) * 0.5, kL - kR) > 0.0 : two == 16;
            vec3 k = left ? kL : kR, f = left ? fL : fR, k2 = left ? kR : kL, f2 = left ? fR : fL;
            float o = min(distance(p, k2), distance(p, f2)) - 0.24;
            skin = min(skin, leg(p, left ? hL : hR, k, f, th));
            if (two == 48)
                skin = min(skin, o < 0.10 ? leg(p, left ? hR : hL, k2, f2, th) : limb(p, k2, f2, 0.10, 0.08));
            if ((two & 16) != 0)
                pad = max(min(limb(p, mix(hL, kL, 0.70), kL, 0.076 * th, 0.063 * th),
                              limb(p, kL, mix(kL, fL, 0.30), 0.063 * th, 0.066 * th)),
                          abs(dot(p - kL, normalize(fL - hL))) - 0.098);
            if ((two & 32) != 0)
                pad = min(pad, max(min(limb(p, mix(hR, kR, 0.70), kR, 0.076 * th, 0.063 * th),
                                       limb(p, kR, mix(kR, fR, 0.30), 0.063 * th, 0.066 * th)),
                                   abs(dot(p - kR, normalize(fR - hR))) - 0.098));
            float a = (two & 16) != 0 ? distance(p, fL) : 9.0, b = (two & 32) != 0 ? distance(p, fR) : 9.0;
            shoe = min(a, b) < 0.36 ? min(shoe_(foot(p, a < b), a < b ? -0.012 : 0.012), max(max(a, b) - 0.21, 0.012))
                                    : min(a, b) - 0.21;
            shoe = max(shoe, -(p.y + 0.002));
        }
    } else
        shorts = p.y - LEGS;
    if ((PARTS & 2) != 0) {
        vec3 q = headed(p);
        float R = LOOK == 3 ? 0.40 : LOOK == 2 ? 0.32 : 0.26, far = length(q);
        if (far > R + 0.10)
            skin = min(skin, (far - R) * HS);
        else {
            float face = length(q * vec3(1.10 + 0.05 * W, 0.94, 1.0) + vec3(0, 0, 0.006)) - 0.120;
            face = smin(face,
                        limb(q, vec3(0, -0.050, 0.030), vec3(0, -0.084 + 0.004 * W, 0.060), 0.066 - 0.010 * W,
                             0.034 - 0.009 * W),
                        0.05);
            if (detail > 0.5) {
                vec3 g = vec3(abs(q.x), q.yz);
                face = smin(face, length(g - vec3(0.044, -0.030, 0.066)) - 0.043, 0.03);
                face = -smin(-face, length((g - vec3(0.041, 0.010, 0.137)) * vec3(0.8, 1.15, 1.0)) - 0.026, 0.02);
                face = min(face, length((g - vec3(0.112 - 0.004 * W, -0.008, -0.004)) * vec3(1.7, 1.0, 1.25)) - 0.029);
                face = smin(
                    face,
                    min(limb(q, vec3(0, 0.012, 0.106), vec3(0, -0.021, 0.126 - 0.003 * W), 0.008, 0.0145 - 0.003 * W),
                        length(g - vec3(0.011, -0.025, 0.115)) - 0.010 + 0.002 * W),
                    0.014);
                face = smin(face, length((q - vec3(0, -0.057, 0.103)) * vec3(0.55, 1.25, 1.0)) - 0.0135, 0.012);
            }
            skin = min(skin, smin(face * HS,
                                  limb(p, che + vec3(0, 0.10, -0.005), hea + vec3(0, -0.03, -0.015), 0.068 - 0.018 * W,
                                       0.058 - 0.012 * W),
                                  0.03));
            bool hat = cam[3].w > 0.5 && K != 4;
            float band = max(length(q * vec3(1.06, 0.94, 1.0) - vec3(0, 0, -0.004)) - 0.1295,
                             abs(q.y - 0.072 + q.z * 0.06) - 0.021);
            // a flat top
            if (LOOK == 0) {
                float a = atan(q.x, q.z + 0.01),
                      side = length(vec2(q.x * 1.06, (q.z + 0.008) * 0.96)) - 0.116 - 0.10 * max(0.0, q.y - 0.09) -
                             0.0022 * sin(a * 34.0) * smoothstep(0.02, 0.09, q.y),
                      lid = q.y - 0.190 + q.z * 0.10 - 0.003 * sin(q.x * 90.0);
                hair = max(-smin(-side, -lid, 0.03), -(q.y - 0.010 - q.z * 0.80));
            } else if (LOOK == 1)
                hair = max(length(q * vec3(1.02, 1.0, 1.0) - vec3(0, 0.066, -0.020)) - 0.142 -
                               0.0100 * sin(q.x * 78.0 + 1.0) * sin(q.y * 78.0) * sin(q.z * 78.0) -
                               0.004 * sin(q.x * 141.0) * sin(q.y * 137.0 + 2.0),
                           -(q.y - 0.025 - q.z * 0.80));  // curls
            else {
                hair = max(length(q * vec3(1.06, 0.90, 0.97) - vec3(0, 0.010, -0.012)) - 0.1305 -
                               (LOOK == 3 ? 0.0055 * abs(sin(q.x * 75.0)) : 0.0016 * sin(q.x * 170.0 + q.y * 30.0)),
                           -(q.y - 0.004 - q.z * 0.80));
                float sway = 0.02 * sin(cam[2].w * 3.0 + float(WHO)) + 0.10 * pB[WHO].z - 0.05 * pE[WHO].z;
                // a high tail
                if (LOOK == 2)
                    hair = min(
                        hair,
                        smin(length(q - vec3(0, 0.140, -0.070)) - 0.036,
                             smin(limb(q, vec3(0, 0.165, -0.090), vec3(sway * 0.5, 0.110, -0.185), 0.032, 0.040),
                                  limb(q, vec3(sway * 0.5, 0.110, -0.185), vec3(sway, -0.100, -0.205), 0.040, 0.011),
                                  0.03) -
                                 0.0022 * sin(q.x * 170.0),
                             0.015));
                else {
                    vec3 z = vec3(abs(q.x), q.yz);
                    float ring = 0.0055 * abs(sin(q.y * 78.0));
                    hair =
                        min(hair, smin(limb(z, vec3(0.098, -0.020, -0.040), vec3(0.108, -0.150, 0.030), 0.020, 0.021) +
                                           ring - 0.003,
                                       limb(z, vec3(0.108, -0.150, 0.030), vec3(0.090, -0.315, 0.118 + sway * 0.2),
                                            0.021, 0.014) +
                                           ring - 0.003,
                                       0.01));
                }
            }  // two braids, to the front
            if (hat) {
                float cap = min(max(length(q * vec3(1.02, 0.80, 0.97) - vec3(0, 0.02, 0)) - 0.138, 0.02 - q.y),
                                length(q - vec3(0.02, 0.215, -0.03)) - 0.042);
                hair = min(LOOK > 1 ? max(hair, q.y - 0.02) : 9.0, cap);
            } else
                hair = min(hair, band);
            hair *= HS;
        }
    }
    float d = skin;
    m = 1.0;
    if (trunk < d) {
        d = trunk;
        m = 2.0;
    }
    if (shorts < d) {
        d = shorts;
        m = 3.0;
    }
    if (pad < d) {
        d = pad;
        m = 6.0;
    }
    if (shoe < d) {
        d = shoe;
        m = 4.0;
    }
    if (hair < d) {
        d = hair;
        m = 5.0;
    }
    return d;
}

// Can this ray meet anything of them at all? The upright round tin they stand in is three times as wide as they are:
// most of the rays in it only pass by, and finding that out in steps of body() costs far more than asking for the way
// past a dozen lines. The radii hold everything body() has (hair, shoes, hands, the bulge smin adds), and a little
// more; f: a pixel, a metre on.
bool nearby(vec3 o, vec3 d, vec3 a, vec3 b, float r, float f) {
    vec3 h = past(o, d, a, b);
    return h.x < r + f * max(0.0, h.z);
}

int touched(vec3 o, vec3 d, float f) {
    int k = 0;
    if (nearby(o, d, pel + vec3(0, -0.04, 0), che + vec3(0, 0.04, 0.02), 0.29, f) || nearby(o, d, sL, sR, 0.14, f))
        k |= 1;
    if (nearby(o, d, hea, hea, ((LOOK == 3 ? 0.40 : LOOK == 2 ? 0.32 : 0.26) + 0.03) * HS, f))
        k |= 2;
    if (nearby(o, d, sL, eL, 0.12, f) || nearby(o, d, eL, aL, 0.10, f) || nearby(o, d, aL, aL + dL * 0.15, 0.13, f))
        k |= 4;
    if (nearby(o, d, sR, eR, 0.12, f) || nearby(o, d, eR, aR, 0.10, f) || nearby(o, d, aR, aR + dR * 0.15, 0.13, f))
        k |= 8;
    if (nearby(o, d, hL, kL, 0.16, f) || nearby(o, d, kL, fL, 0.14, f) ||
        nearby(o, d, fL - vec3(0, -rL.y, rL.x) * 0.05, fL + vec3(0, -rL.y, rL.x) * 0.14, 0.15, f))
        k |= 16;
    if (nearby(o, d, hR, kR, 0.16, f) || nearby(o, d, kR, fR, 0.14, f) ||
        nearby(o, d, fR - vec3(0, -rR.y, rR.x) * 0.05, fR + vec3(0, -rR.y, rR.x) * 0.14, 0.15, f))
        k |= 32;
    return k;
}

// painted tongues of fire, y going up from where they start: how far inside one
// drawn ones, from y 0 up: how far inside, in metres
float flames(float x, float y, float tall, float seed) {
    float best = 0.010 - y, c = floor(x / 0.074);
    for (int i = -1; i <= 1; i++) {
        float id = c + float(i), h = 0.42 + 0.58 * hash(vec2(id * 1.7 + 3.0, seed)), v = y / (tall * h),
              o = (id + 0.5) * 0.074 + 0.034 * sin(v * 3.2 + id * 2.3) * v;
        best = max(best, 0.054 * (1.0 - v) * (0.62 + 0.75 * clamp(v, 0.0, 1.0)) - abs(x - o));
    }
    return best;
}

float tongue(float x, float y, float tall, float seed) {
    float v = y / tall;
    x += 0.012 * sin(v * 6.0 + x * 40.0);
    return 0.30 + 1.05 * noise(vec2(x * 17.0 + seed, v * 0.7 + seed)) - v;
}

float digit(vec2 p, int n, float f, float w) {              // block numbers, a hand high
    int b = n == 0 ? 7 : n == 1 ? 79 : n == 2 ? 109 : 111;  // 7, 3, 5, 9 in seven strokes
    vec2 h = vec2(0.045, 0.085);
    float e = 9.0;
    vec2 q = abs(p);
    if ((b & 1) != 0)
        e = min(e, max(q.x - h.x, abs(p.y - h.y)));
    if ((b & 8) != 0)
        e = min(e, max(q.x - h.x, abs(p.y + h.y)));
    if ((b & 64) != 0)
        e = min(e, max(q.x - h.x, q.y));
    if ((b & 2) != 0)
        e = min(e, max(abs(p.x - h.x), abs(p.y - h.y * 0.5) - h.y * 0.5));
    if ((b & 4) != 0)
        e = min(e, max(abs(p.x - h.x), abs(p.y + h.y * 0.5) - h.y * 0.5));
    if ((b & 16) != 0)
        e = min(e, max(abs(p.x + h.x), abs(p.y + h.y * 0.5) - h.y * 0.5));
    if ((b & 32) != 0)
        e = min(e, max(abs(p.x + h.x), abs(p.y - h.y * 0.5) - h.y * 0.5));
    // a seven leans
    if (n == 0) {
        e = max(q.x - h.x, abs(p.y - h.y));
        vec2 a = vec2(h.x, h.y), g = p - a, k = vec2(-0.022, -h.y) - a;
        e = min(e, max(length(g - k * clamp(dot(g, k) / dot(k, k), 0.0, 1.0)), -h.y - w - p.y));
    }
    return smoothstep(w + f, w - f, e);
}

void people(vec3 o, vec3 d, inout float t, float px) {
    for (int i = 0; i < 4; i++) {
        vec4 a = pA[i];
        if (a.w < -0.5)
            continue;
        vec2 q = o.xz - a.xy;
        float A = dot(d.xz, d.xz), B = dot(q, d.xz),
              C = dot(q, q) -
                  (abs(legs.w - float(i)) < 0.5
                       ? 0.95
                       : max(mix(0.24, 0.42,
                                 min(1.0, (abs(pB[i].z) + abs(pE[i].x)) * 4.0 + max(0.0, -pB[i].y) +
                                              max(0.0, pB[i].y - 1.0))),
                             mix(0.24, 0.34, min(1.0, 4.0 * (pC[i].x + pC[i].w + pD[i].z + pD[i].x * 0.2))))),
              h = B * B - A * C;
        if (h < 0.0)
            continue;
        h = sqrt(h);
        float s = max(0.05, (-B - h) / A), e = min(t, (-B + h) / A);
        if (s > e)
            continue;
        {
            float y0 = o.y + d.y * s, y1 = o.y + d.y * e;
            if (min(y0, y1) >
                    (max(pB[i].y, max(armR.w, armL.w) * step(abs(legs.w - float(i)), 0.5)) > 0.01 ? 2.5 : 2.1) +
                        pB[i].w ||
                max(y0, y1) < 0.0)
                continue;
        }
        float cs = cos(a.z), sn = sin(a.z);
        vec3 lo = vec3(q.x * cs + q.y * sn, o.y, q.x * sn - q.y * cs),
             ld = vec3(d.x * cs + d.z * sn, d.y, d.x * sn - d.z * cs);
        WHO = i;
        LOOK = int(pD[i].w + 0.5);
        W = LOOK > 1 ? 1.0 : 0.0;
        int seat = int(a.w + 0.5);
        PARTS = touched(lo, ld, px * 1.5);
        if (PARTS == 0)
            continue;
        float m = 0.0, g = 0.0, near = 9.0, ns = 0.0;
        bool hit = false;
        float eps = max(0.0008 + 0.0002 * s, 0.30 * px * s);
        for (int k = 0; k < 40; k++) {
            g = body(lo + ld * s, m);
            if (g < eps) {
                hit = true;
                break;
            }
            if (g < near * s) {
                near = g / s;
                ns = s;
            }
            s += g * 0.95;
            if (s > e)
                break;
        }
        float there = 1.0;
        if (!hit) {
            there = 1.0 - near / px;
            if (there <= 0.0)
                continue;
            s = ns;
            body(lo + ld * s, m);
        }
        vec3 p = lo + ld * s;
        vec2 u = vec2(0.004, -0.004);
        float x;
        vec3 n = normalize(u.xyy * body(p + u.xyy, x) + u.yyx * body(p + u.yyx, x) + u.yxy * body(p + u.yxy, x) +
                           u.xxx * body(p + u.xxx, x));
        float f = px * s, aura = pC[i].y, hurt = pC[i].x;
        vec3 team = hue(a.w),
             k = LOOK == 0   ? vec3(0.50, 0.265, 0.155)
                 : LOOK == 1 ? vec3(0.17, 0.075, 0.042)
                 : LOOK == 2 ? vec3(0.66, 0.37, 0.23)
                             : vec3(0.29, 0.135, 0.075),
             white = vec3(0.86), black = vec3(0.018, 0.017, 0.022), em = vec3(0), flesh = k,
             trim = mix(team, vec3(1.0, 0.62, 0.16), seat == 0 ? 0.42 : 0.12),
             deep = seat == 1 ? vec3(0.008, 0.035, 0.24) : black * 1.4;
        bool bare = m == 1.0;
        float mid = p.x - mix(pel.x, che.x, clamp((p.y - pel.y) / 0.43, 0.0, 1.0)),
              side = atan(abs(mid), n.z < 0.0 ? -p.z : p.z) * 0.17;
        if (m == 1.0) {
            vec3 z = headed(p);
            float g = f / HS;
            if (z.z > 0.03 && abs(z.x) < 0.11 && z.y < 0.12 && z.y > -0.14) {
                vec3 ink = LOOK == 2 ? vec3(0.22, 0.10, 0.03) : vec3(0.025, 0.015, 0.012), base = k;
                vec2 g2 = vec2(abs(z.x) - 0.041, z.y - 0.010);
                float shut = step(0.25, hurt + pC[i].w), joy = max(max(0.0, -pB[i].y), pD[i].z),
                      sx = z.x < 0.0 ? -1.0 : 1.0;
                // cheeks, nose
                k = mix(k, k * vec3(1.12, 0.74, 0.70),
                        0.42 * smoothstep(0.034, 0.008, length(vec2(abs(z.x) - 0.056, z.y + 0.030))));
                k = mix(k, k * vec3(1.0, 0.62, 0.58), 0.35 * smoothstep(0.018, 0.004, length(z.xy + vec2(0, 0.024))));
                float lid = 0.0135 - g2.x * g2.x * 20.0 + 0.10 * g2.x * (0.6 + W), low = -0.0110 + g2.x * g2.x * 14.0,
                      eye = max(max(g2.y - lid, low - g2.y), abs(g2.x) - 0.0225),
                      open = (1.0 - shut) * smoothstep(g, -g, eye);
                vec2 look = vec2(g2.x - 0.001 * sx, g2.y - 0.0005);
                float ir = length(look);
                k = mix(k, k * 0.55,
                        (1.0 - shut) * 0.8 * smoothstep(0.007, 0.0, abs(g2.y - lid - 0.004)) * step(abs(g2.x), 0.024));
                k = mix(k, vec3(0.80, 0.79, 0.77) * (0.70 + 0.30 * smoothstep(0.0, 0.010, lid - g2.y)), open);
                vec3 iris = LOOK == 0   ? vec3(0.10, 0.17, 0.07)
                            : LOOK == 2 ? vec3(0.04, 0.17, 0.34)
                                        : vec3(0.095, 0.040, 0.014);
                k = mix(k, iris * (0.7 + 1.1 * smoothstep(0.003, 0.010, ir)), open * smoothstep(g, -g, ir - 0.0112));
                k = mix(k, vec3(0.006),
                        open * max(smoothstep(g, -g, ir - 0.0052), 0.8 * stroke(ir - 0.0112, 0.0012, g)));
                em += vec3(0.75) * open *
                      smoothstep(g, -g, length(vec2(z.x * 1.0 - sx * 0.041 + 0.0042, g2.y - 0.0052)) - 0.0028);
                k = mix(k, ink,
                        (1.0 - shut) * smoothstep(g, -g, abs(g2.y - lid) - 0.0014 - 0.0012 * W) *
                            smoothstep(0.026 + 0.004 * W, 0.022 + 0.004 * W, abs(g2.x)));
                k = mix(k, ink,
                        shut *
                            smoothstep(g, -g, max(abs(g2.y + 0.002 + g2.x * g2.x * 10.0) - 0.0024, abs(g2.x) - 0.020)));
                float brow = abs(g2.y - 0.0270 - 0.05 * g2.x + g2.x * g2.x * 9.0 - 0.004 * joy) -
                             mix(0.0066 - 0.0022 * W, 0.0030, smoothstep(0.0, 0.028, g2.x));
                k = mix(k, ink, 0.92 * smoothstep(g + 0.001, -g, max(brow, abs(g2.x - 0.002) - 0.026)));
                vec2 mo = z.xy + vec2(0, 0.057);
                float bow = mo.y - mo.x * mo.x * (8.0 + 5.0 * joy - 22.0 * hurt), wide = 0.030 + 0.006 * joy,
                      gape = 0.0008 + 0.0125 * max(joy, hurt) * max(0.0, 1.0 - pow(abs(mo.x) / wide, 2.0));
                vec3 lip = mix(k * vec3(0.92, 0.56, 0.52), k * vec3(0.98, 0.34, 0.36) + vec3(0.06, 0.0, 0.01), W);
                float lips = max(abs(bow + 0.002) - gape -
                                     (0.0068 + 0.0012 * W) * (1.0 - pow(min(1.0, abs(mo.x) / (wide + 0.002)), 2.5)),
                                 abs(mo.x) - wide - 0.002);
                if (LOOK == 0) {
                    float jaw = smoothstep(-0.012, -0.034, z.y) *
                                smoothstep(0.058, 0.074, abs(z.x) + max(0.0, -z.y - 0.06) * 0.5),
                          ringd = abs(length((z.xy + vec2(0, 0.064)) * vec2(1.0, 1.02)) - 0.041),
                          goat = smoothstep(0.0125, 0.0055, ringd) * smoothstep(-0.026, -0.036, z.y);
                    goat = max(goat, smoothstep(0.018, 0.010, length((z.xy + vec2(0, 0.098)) * vec2(0.8, 0.8))));
                    k = mix(k, vec3(0.055, 0.028, 0.016),
                            max(goat * 0.88, jaw * 0.42) * (0.88 + 0.12 * sin(z.x * 900.0) * sin(z.y * 900.0)));
                }
                k = mix(k, lip, 0.9 * smoothstep(g, -g, lips));
                float gap = max(abs(bow) - gape, abs(mo.x) - wide);
                k = mix(k,
                        mix(vec3(0.10, 0.015, 0.015), vec3(0.88, 0.87, 0.84),
                            smoothstep(-g, g, bow + 0.004 * joy) * step(0.02, joy)),
                        smoothstep(g, -g, gap));
            }
            float along = dot(p - eR, aR - eR) / dot(aR - eR, aR - eR), th2 = 1.05 - 0.19 * W,
                  onR = arm(p, sR, eR, aR, th2), onL = arm(p, sL, eL, aL, th2),
                  al = dot(p - eL, aL - eL) / dot(aL - eL, aL - eL);
            // a sleeve over the elbow
            if (onR < 0.010 && length(p - che) > 0.12) {
                float v = dot(p - sR, eR - sR) / dot(eR - sR, eR - sR), w2 = min(v - 0.42, 0.56 - along),
                      far = w2 * 0.3;
                if (w2 > 0.0)
                    k = mix(black * 1.7, trim, stroke(far - 0.004, 0.004, f));
                if (along > 0.78 && along < 0.97)
                    k = team * 0.85;
            }
            if (onL < 0.006 && al > 0.78 && al < 0.97 && length(p - aL) < 0.09)
                k = team * 0.85;
            float sock = min(length(p - fL), length(p - fR));
            if (sock < 0.245 && p.y < min(fL.y, fR.y) + 0.40)
                k = mix(white, team, max(stroke(sock - 0.222, 0.007, f), stroke(sock - 0.202, 0.004, f)));
        } else if (m == 2.0) {  // the shirt: a colour and a pattern a side
            float y = p.y - pel.y, top = che.y + 0.07 - p.y;
            k = mix(team * 0.80, team * 0.30, smoothstep(0.05, 0.45, y));
            vec3 hot = mix(team, vec3(1.0, 0.95, 0.75), 0.55);
            float z2;
            if (seat == 0) {
                z2 = flames(side + 0.03, y + 0.045, 0.27, 2.0);
                k = deep;
                k = mix(k, vec3(0.86, 0.07, 0.015), smoothstep(-f, f, z2));
                k = mix(k, vec3(1.0, 0.34, 0.02), smoothstep(-f, f, z2 - 0.0065));
                k = mix(k, vec3(1.0, 0.72, 0.10), smoothstep(-f, f, z2 - 0.0150));
                em += k * 0.9 * step(0.0, z2) * (0.08 + aura);
            } else if (seat == 1) {
                float zig = (abs(fract(y * 5.5) - 0.5) - 0.25) * 0.13, x = abs(side - 0.17 - zig * (1.0 - y));
                k = mix(vec3(0.008, 0.05, 0.30), black, smoothstep(0.10, 0.50, y));
                k = mix(k, vec3(0.03, 0.30, 0.95), stroke(x, 0.030, f));
                k = mix(k, vec3(0.75, 0.95, 1.0), stroke(x, 0.012, f));
                em += vec3(0.10, 0.55, 1.0) * stroke(x, 0.018, f) * (0.35 + 1.2 * aura);
            } else if (seat == 2) {
                z2 = 0.18 + 1.0 * noise(vec2(side * 30.0, 4.0)) * noise(vec2(side * 11.0, 9.0)) * 2.0 -
                     (top + 0.02) / 0.26;
                k = black * 1.5;
                k = mix(k, vec3(0.10, 0.62, 0.05), smoothstep(0.0, f * 6.0, z2));
                k = mix(k, vec3(0.55, 1.0, 0.18), smoothstep(0.0, f * 6.0, z2 - 0.32));
                em += vec3(0.20, 0.95, 0.06) * smoothstep(0.0, f * 6.0, z2) * (0.12 + aura);
            } else {
                vec2 r2 = vec2(side, p.y - che.y + 0.045);
                float ray = abs(fract(atan(r2.y, r2.x) * 14.0 / 6.2831853) - 0.5),
                      z3 = (ray - 0.25) * length(r2) * 0.45;
                k = mix(vec3(0.95, 0.52, 0.03), vec3(0.10, 0.045, 0.01), smoothstep(-f, f, z3));
                em += vec3(1.0, 0.60, 0.08) * smoothstep(f, -f, z3) * (0.06 + 0.8 * aura);
            }
            vec3 arms = vec3(abs(mid), p.yz) - vec3(sR.x - che.x, (sL.y + sR.y) * 0.5, mix(sL.z, sR.z, step(0.0, mid)));
            float back = smoothstep(0.2, -0.2, n.z),
                  hole = length((arms - vec3(0.030 * back, 0, 0)) * vec3(1.0, 0.80, 0.55)) - 0.094 + 0.010 * back,
                  neck = length(p - che - vec3(0, 0.150, 0.012)) - 0.108;
            k = mix(k, trim,
                    max(max(smoothstep(f, -f, abs(neck) - 0.009), smoothstep(f, -f, abs(hole) - 0.008)),
                        smoothstep(f, -f, abs(p.y - pel.y + 0.047) - 0.010)));
            if (min(neck, hole) < -0.006) {
                k = flesh;
                em = vec3(0);
                bare = true;
            }
            if (!bare) {
                vec2 no = vec2(n.z < 0.0 ? mid : -mid, p.y - che.y + (n.z < 0.0 ? 0.158 : 0.062));
                float edge = digit(no, i, f, 0.031);
                k = mix(k, black, edge);
                em *= 1.0 - edge;
                k = mix(k, vec3(0.92), digit(no, i, f, 0.017));
                // the name on a dark plate, over the number
                if (n.z < 0.0) {
                    float half_ = 0.146 - 0.026 * W;
                    vec2 u2 = vec2(mid, che.y + 0.014 - p.y), c2 = abs(u2) - vec2(half_ - 0.010, 0.036);
                    float rim = length(max(c2, 0.0)) + min(max(c2.x, c2.y), 0.0) - 0.012,
                          plate = smoothstep(f, -f, rim);
                    if (plate > 0.0) {
                        vec2 at =
                            vec2(u2.x / (2.0 * half_) + 0.5, (clamp(u2.y / 0.096 + 0.5, 0.03, 0.97) + float(i)) * 0.25);
                        float ink = textureLod(names, at, max(0.0, log2(f * 256.0 / half_) - 0.5)).a;
                        ink = smoothstep(0.12, 0.72, ink);
                        k = mix(k, mix(vec3(0.012), team, smoothstep(-0.0045 - f, -0.0045 + f, rim)), plate);
                        em = em * (1.0 - plate) + vec3(0.42) * ink * plate;
                        k = mix(k, vec3(1.0), ink * plate);
                    }
                }
            }
        } else if (m == 3.0) {
            bool l = dot(p - kL, p - kL) < dot(p - kR, p - kR);
            vec3 h2 = l ? hL : hR, k2 = l ? kL : kR, tt = l ? tL : tR,
                 off = p - mix(h2, k2, dot(p - h2, tt) / length(k2 - h2));
            float up2 = -dot(p - mix(h2, k2, 0.76), tt),
                  z2 = flames(atan(off.x, off.z) * 0.112 + (l ? 0.0 : 0.4), up2 - 0.016, 0.17, 5.0);
            k = deep;
            k = mix(k, seat == 0 ? vec3(0.86, 0.07, 0.015) : team * 0.55, smoothstep(-f, f, z2));
            k = mix(k, seat == 0 ? vec3(1.0, 0.34, 0.02) : team, smoothstep(-f, f, z2 - 0.0065));
            k = mix(k, seat == 0 ? vec3(1.0, 0.72, 0.10) : mix(team, vec3(1), 0.7), smoothstep(-f, f, z2 - 0.0150));
            em += k * step(0.0, z2) * (0.05 + aura * 0.8);
            k = mix(k, trim, smoothstep(f, -f, up2 - 0.012));
            if (dot(n, tt) > 0.85)
                k = black * 0.4;
        } else if (m == 4.0) {
            bool l = distance(p, fL) < distance(p, fR);
            vec3 z = foot(p, l);
            k = mix(team * 0.75, black * 1.5, smoothstep(-0.004, 0.004, z.y + 0.030 + 0.22 * (z.z - 0.03)));
            if (z.z > 0.01 && z.z < 0.085 && abs(z.x) < 0.030)
                k = mix(k, team, stroke(fract((z.z - z.y) * 34.0) / 34.0 - 0.0147, 0.0045, f));
            k = mix(k, white, stroke(z.y + 0.030 + 0.22 * (z.z - 0.03), 0.005, f));
            if (z.y < -0.062) {
                k = team * 0.9;
                em += team * (K > 2 ? 0.9 : 0.12) + team * aura;
            }
        } else if (m == 6.0)
            k = black * 1.6 + 0.004 * sin(p.y * 420.0);
        else if (m == 5.0) {
            vec3 z = headed(p);
            if (cam[3].w > 0.5 && K != 4)
                k = z.y < 0.018                  ? (LOOK == 2 ? vec3(0.80, 0.48, 0.14) : vec3(0.03, 0.02, 0.02))
                    : z.y < 0.060 || z.y > 0.172 ? vec3(0.9)
                                                 : vec3(0.72, 0.03, 0.03);
            else {
                k = LOOK == 2   ? mix(vec3(0.50, 0.28, 0.075), vec3(0.93, 0.66, 0.27),
                                      0.25 + 0.65 * noise(vec2(z.x * 170.0, z.y * 14.0 + z.z * 14.0)))
                    : LOOK == 0 ? mix(vec3(0.085, 0.040, 0.022), vec3(0.17, 0.085, 0.045),
                                      noise(vec2(atan(z.x, z.z) * 24.0, z.y * 9.0))) *
                                      mix(0.75, 1.0, smoothstep(0.02, 0.09, z.y))
                    : LOOK == 3 ? vec3(0.055, 0.028, 0.020)
                                : vec3(0.050, 0.028, 0.020);
                if (LOOK == 3 && (abs(z.y + 0.300) < 0.012) || LOOK == 2 && length(z - vec3(0, 0.152, -0.080)) < 0.040)
                    k = team;
                if (abs(z.y - 0.072 + z.z * 0.06) < 0.0225 &&
                    length(z * vec3(1.06, 0.94, 1.0) - vec3(0, 0, -0.004)) < 0.1312) {
                    k = mix(team * 0.9, trim, stroke(abs(z.y - 0.072 + z.z * 0.06) - 0.017, 0.002, f));
                    em += team * (0.05 + aura);
                }
            }
        }
        // light through skin
        float dark = clamp(0.45 + p.y * 0.5, 0.45, 1.0) * (0.55 + 0.45 * smoothstep(0.0, 0.10, body(p + n * 0.10, x)));
        vec3 nw = vec3(n.x * cs + n.z * sn, n.y, n.x * sn - n.z * cs), c = lit(k, nw, d,
                                                                               m == 4.0   ? 0.3
                                                                               : bare     ? 0.16
                                                                               : m == 5.0 ? 0.12
                                                                                          : 0.05) *
                                                                               dark +
                                                                           em;
        if (bare)
            c += k * vec3(0.85, 0.30, 0.16) * pow(max(0.0, 1.0 + dot(nw, d)), 2.0) * 0.40;
        for (int j = 0; j < 8; j++) {
            vec4 h2 = head(j);
            if (h2.w < 0.01)
                break;
            {
                vec3 l = h2.xyz - (o + d * s);
                float e2 = dot(l, l);
                c += k * glowOf(tail(j).w) * h2.w * 1.3 * max(0.0, dot(nw, l) / sqrt(e2)) / (0.4 + e2);
            }
        }
        for (int j = 0; j < 4; j++)
            if (xA[j].w >= 0.0) {
                vec3 l = xA[j].xyz - (o + d * s);
                float e2 = dot(l, l);
                c += k * glowOf(xB[j].y + 2.0) * xB[j].x * 4.0 * exp(-xA[j].w * 5.0) *
                     (0.3 + max(0.0, dot(nw, l) / sqrt(e2))) / (0.3 + e2);
            }
        if (hurt > 0.01) {
            float z2 = noise(p.xy * 9.0 + vec2(0, -cam[2].w * 5.0));
            c += vec3(1.5, 0.42, 0.10) * hurt * smoothstep(0.35, 0.8, z2 + hurt * 0.3) * 0.9;
        }
        if (aura > 0.01)
            c += team * aura * pow(max(0.0, 1.0 + dot(nw, d)), 2.5) * 0.75;
        over(c, there);
        if (hit)
            t = s;
    }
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
        burn(k, pA[i].w + 2.0, 0.75);
        add(hue(pA[i].w) * 0.16 * A * exp(-h.x * 3.2));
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
    people(o, d, t, px);
    auras(o, d, t);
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
