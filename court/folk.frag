#version 440
#extension GL_GOOGLE_include_directive : enable
// How the four look: skin and hair from ui/qml/people.png, the kit painted, its creases from ui/qml/folds.png. Painted
// once more it says how far they are, for play.frag to put the balls and the fire before or behind them.
layout(location = 0) in vec3 rest;
layout(location = 1) in vec3 wn;
layout(location = 2) in vec3 wp;
layout(location = 3) in vec3 how;
layout(location = 4) in float mat_;
layout(location = 0) out vec4 fragColor;
#include "folk.glsl"
layout(binding = 2) uniform sampler2D names;    // for the backs: four rows
layout(binding = 3) uniform sampler2D numbers;  // … and numbers, side by side
layout(binding = 4) uniform sampler2D folk;
layout(binding = 5) uniform sampler2D folds;
layout(binding = 8) uniform sampler2D paint;  // the model's own (court/bodies/photo/game.py)
layout(binding = 6) uniform sampler2D sides;  // the heads from the side, each bent to its body (court/bodies/sides.py)
#include "common.glsl"

vec3 glowOf(float w) {
    return w > 1.5   ? mix(hue(w - 2.0), vec3(1.0, 0.5, 0.2), 0.12)
           : w > 0.5 ? vec3(1.0, 0.66, 0.18)
                     : vec3(1.0, 0.32, 0.06);
}

float flames(float x, float y, float tall, float seed) {
    float best = 0.010 - y, c = floor(x / 0.074);
    for (int i = -1; i <= 1; i++) {
        float id = c + float(i), h = 0.42 + 0.58 * hash(vec2(id * 1.7 + 3.0, seed)), v = y / (tall * h),
              o = (id + 0.5) * 0.074 + 0.034 * sin(v * 3.2 + id * 2.3) * v;
        best = max(best, 0.054 * (1.0 - v) * (0.62 + 0.75 * clamp(v, 0.0, 1.0)) - abs(x - o));
    }
    return best;
}

vec3 skinOf(vec2 at, float lod) {  // a place in this one's row: across in 64 dots, down 0-1
    vec3 c = textureLod(folk, vec2(at.x / 12.0, (look + clamp(at.y, 0.004, 0.996)) * 0.25), lod).rgb;
    return c * c * (0.30 * c + 0.70);
}

vec3 sideOf(vec3 p, float lod) {
    vec2 at = clamp(vec2(p.z + 0.075, 1.855 - p.y) / 0.29, 0.01, 0.99);
    vec3 c = textureLod(sides, vec2((look + at.x) * 0.25, at.y), max(lod, 0.0)).rgb;
    return c * c * (0.30 * c + 0.70);
}

float crease(vec2 p, float back, float lod) {
    vec2 a =
        vec2((clamp(back > 0.5 ? p.x : -p.x, -0.255, 0.255) + 0.26) / 0.52, (1.58 - clamp(p.y, 0.53, 1.57)) / 1.06);
    return textureLod(folds, vec2((look * 2.0 + back + a.x) / 8.0, a.y), lod).r * 2.0 - 1.004;
}

float collar(vec3 p) {  // above it there is no shirt
    float x = abs(p.x);
    return p.y - mix(1.541 + 0.8 * (x - 0.080 + length(vec2(x - 0.080, 0.022))),
                     1.448 + x * 1.02 + max(0.0, x - 0.085) * 0.6, smoothstep(-0.03, 0.06, p.z));
}

// Where crown, eyes, nose, mouth and chin are on each body (court/bodies prints it), and in its picture, in dots down;
// how wide eyes and head are, and the half width of the head in the picture. For each dot on the screen: the rings are
// too coarse
const float CROWN[4] = float[4](1.8326, 1.8379, 1.8458, 1.8399), EYES = 1.7190,
            NOSE[4] = float[4](1.6737, 1.6743, 1.6856, 1.6831), MOUTH[4] = float[4](1.6444, 1.6454, 1.6484, 1.6495),
            CHIN[4] = float[4](1.5950, 1.5923, 1.5997, 1.6028), EYE[4] = float[4](0.0315, 0.0334, 0.0361, 0.0347),
            WIDE[4] = float[4](0.0755, 0.0799, 0.0865, 0.0832), HALF[4] = float[4](63.0, 65.0, 63.0, 64.0);
const vec4 DOWN[4] =
    vec4[4](vec4(30, 170, 197, 247), vec4(30, 173, 201, 249), vec4(24, 170, 194, 238), vec4(24, 169, 196, 244));

vec2 faceOf(vec3 p, int l) {  // -0.5 to 0.5 across, 0 to 1 down
    float a = abs(p.x), y = p.y, d;
    vec4 at = DOWN[l];
    if (y > EYES)
        d = mix(131.0, at.x, (y - EYES) / (CROWN[l] - EYES));
    else if (y > NOSE[l])
        d = mix(131.0, at.y, (EYES - y) / (EYES - NOSE[l]));
    else if (y > MOUTH[l])
        d = mix(at.y, at.z, (NOSE[l] - y) / (NOSE[l] - MOUTH[l]));
    else if (y > CHIN[l])
        d = mix(at.z, at.w, (MOUTH[l] - y) / (MOUTH[l] - CHIN[l]));
    else
        d = at.w + (CHIN[l] - y) * 700.0;
    a = a < EYE[l] ? a / EYE[l] * 33.0 : 33.0 + (a - EYE[l]) / (WIDE[l] - EYE[l]) * (HALF[l] - 33.0);
    return vec2(-sign(p.x) * a / 256.0, d / 288.0);
}

const vec2 EYELID = vec2(0.80, 0.50);  // in `paint`: skin

vec3 lean(vec3 n, float up, float side, float how) {  // the folds of a model's cloth
    vec3 u = normalize(cross(vec3(0, 1, 0.001), n));
    return normalize(n + (vec3(0, 0.55 * up, 0) + u * clamp(side * 2.0 - 1.0, -0.7, 0.7) * 0.9) * how);
}

// Skin takes light softly: it goes some way round to the far side. The lamps hang high: without this the shoulders burn
// out and the face stays in the dark
vec3 skinLit(vec3 c, vec3 n, vec3 d, float gloss) {
    float k = clamp((dot(n, SUN) + 0.55) / 1.55, 0.0, 1.0), s = 0.5 + 0.5 * n.y;
    return c * (AMB * (0.75 + 0.40 * s) + KEY * (0.20 + 0.62 * k)) +
           BACK * pow(max(0.0, 1.0 + dot(n, d)), 3.0) * 0.35 * c +
           gloss * KEY * pow(max(0.0, dot(reflect(d, n), SUN)), 14.0);
}

float chin(vec3 p) {  // the neck in the shadow of it
    return 1.0 - 0.36 * smoothstep(1.625, 1.590, p.y) * smoothstep(1.50, 1.565, p.y) * smoothstep(-0.03, 0.05, p.z);
}

vec3 fire(vec3 k, float z, float f, vec3 a, vec3 b, vec3 c) {
    k = mix(k, a, smoothstep(-f, f, z));
    k = mix(k, b, smoothstep(-f, f, z - 0.0065));
    return mix(k, c, smoothstep(-f, f, z - 0.0150));
}

void main() {
    if (far_ > 0.5) {
        float v = clamp(length(wp - cam[0].xyz) / 80.0, 0.0, 1.0) * 16777215.0;
        fragColor =
            vec4(floor(v / 65536.0) / 255.0, floor(mod(v, 65536.0) / 256.0) / 255.0, floor(mod(v, 256.0)) / 255.0, 1.0);
        return;
    }
    setup();
    int m = int(mat_ + 0.5), i = int(who);
    vec3 p = rest, eye = cam[0].xyz, d = wp - eye, n = normalize(wn);
    float t = length(d);
    d /= t;
    if (dot(n, d) > 0.15)
        n = normalize(n - d * (dot(n, d) - 0.15));
    vec4 a = pA[i];
    float f = max(length(dFdx(p)), length(dFdy(p))) * 0.75 + 1e-5, aura = pC[i].y, hurt = pC[i].x, W = female;
    int seat = int(a.w + 0.5);
    vec3 team = hue(a.w), k = skinOf(vec2(8.5, 0.55), 5.0), white = vec3(0.80), black = vec3(0.018, 0.017, 0.022),
         em = vec3(0), trim = mix(team, vec3(1.0, 0.62, 0.16), seat == 0 ? 0.42 : 0.12),
         deep = seat == 1 ? vec3(0.008, 0.035, 0.24) : black * 1.4, flesh = k;
    bool cloth = false, bare = true, soft = false, own = model > 0.5;
    vec3 ink_ = texture(paint, how.xy).rgb;  // (here, where every dot does it: it needs its neighbours)
    float fold = own ? clamp(ink_.r * 3.2 - 1.6, -1.0, 1.0) : 0.0;
    float gloss = 0.05, dark = clamp(0.62 + p.y * 0.30, 0.0, 1.0), lod = log2(f * 900.0) - 0.5,
          back = step(p.z, -0.005);
    if (own && m < 15) {
        dark = 1.0;
        if (m == 4 || m == 5) {
            m = m == 4 ? 2 : p.x < 0.0 ? 10 : 11;
            cloth = true;
            gloss = 0.018;
        } else {
            k = ink_ * ink_ * (0.30 * ink_ + 0.70) * (m == 3 ? 0.70 : m == 2 ? 0.80 : 1.15);
            if (m == 1)  // the lamps are yellower than the light in the pictures
                k = ink_ * ink_ * (0.30 * ink_ + 0.70) * vec3(0.630, 0.612, 0.678);
            if (m == 3)  // the hair's own edge runs through skin: that takes the light as the rest of the skin
                k *= mix(vec3(1.0), vec3(0.630, 0.612, 0.678) / 0.70, smoothstep(0.26, 0.46, ink_.g));
            soft = m <= 3;
            bare = m == 1;
            gloss = m == 1 ? 0.035 : m == 2 ? 0.0 : m == 7 ? 0.12 : 0.02;
            if (m == 2 && max(step(0.25, hurt + pC[i].w),
                              smoothstep(0.024, 0.012, abs(fract(cam[2].w * 0.27 + who * 0.37) - 0.5))) > 0.5) {
                vec3 lid = textureLod(paint, EYELID, 4.0).rgb;
                k = lid * lid * (0.30 * lid + 0.70) * 0.80;
            }
            if (m == 7 && p.y < 0.012)
                em += team * (K > 2 ? 0.35 : 0.04) + team * aura;
            m = 0;
        }
    }
    if (m == 0) {
    } else if (m == 1) {
        int l = int(look + 0.5);
        vec2 g = faceOf(p, l);  // the pictures are looked at from the front
        float v = g.y, most = mix(0.226, 0.150, smoothstep(0.70, 0.88, v)), wide = clamp(g.x, -0.205, 0.205);
        g.x = clamp(g.x, -most, most);
        vec2 e = vec2(abs(g.x) - 0.130, v - 0.455);
        float joy = max(max(0.0, -pB[i].y), pD[i].z), beat = fract(cam[2].w * 0.27 + who * 0.37),
              shut = max(step(0.25, hurt + pC[i].w), smoothstep(0.024, 0.012, abs(beat - 0.5)));
        v += joy * (look > 1.5 ? 0.012 : 0.018) *
             exp(-pow((abs(g.x) - 0.085) / 0.046, 2.0) - pow((v - DOWN[l].z / 288.0) / 0.040, 2.0));
        v -= shut * 0.048 * smoothstep(1.0, 0.7, length(e * vec2(14.0, 31.0)));
        // the hairline runs from the temple down past the ear: before it the front picture, behind it the back one
        float up = p.y - EYES, z = p.z - (l == 1 ? 0.0 : mix(-0.035, 0.052, smoothstep(-0.050, 0.050, up))),
              soft_ = l == 1   ? 0.026
                      : l == 0 ? 0.015
                               : 0.009;
        vec3 x = skinOf(vec2((0.5 + g.x) * 4.0, min(v, 0.90)), lod),
             y = skinOf(vec2((1.5 - wide) * 4.0, min(v, 0.80)), lod);
        float round_ = atan(abs(p.x), p.z - 0.042), far = lod + 0.97,
              aside =
                  smoothstep(0.60, 0.92, round_) * smoothstep(2.55, 2.05, round_) * smoothstep(0.018, 0.048, abs(p.x));
        y = mix(mix(y, x, smoothstep(-soft_, soft_, z)), sideOf(p, far), aside);
        k = mix(y, k, mix(smoothstep(CHIN[l] - 0.001, CHIN[l] - 0.016, p.y), smoothstep(1.616, 1.592, p.y), aside));
        if (how.x > 1.5)  // an ear, a little darker where it is deep
            k = sideOf(p, far) * (1.0 - 0.25 * clamp(how.x - 2.0, 0.0, 1.0));
        dark = chin(p);
        gloss = 0.05;
    } else if (m == 2) {
        float c = own ? -1.0 : collar(p), y = p.y - (own ? 1.055 : 0.98), top = 1.48 - p.y, side = atan(abs(p.x), back > 0.5 ? -p.z : p.z) * 0.17;
        dark = own ? 1.0 : chin(p);
        if (c < 0.003) {
            bare = false;
            vec3 q = vec3(0);
            float z;
            if (seat == 0) {
                z = flames(side + 0.03, y + 0.005, 0.27, 2.0);
                q = fire(deep, z, f, vec3(0.86, 0.07, 0.015), vec3(1.0, 0.34, 0.02), vec3(1.0, 0.72, 0.10));
                em += q * 0.9 * step(0.0, z) * (0.08 + aura);
            } else if (seat == 1) {
                float zig = (abs(fract(y * 5.5) - 0.5) - 0.25) * 0.13, x = abs(side - 0.17 - zig * (1.0 - y));
                q = mix(vec3(0.008, 0.05, 0.30), black, smoothstep(0.10, 0.50, y));
                q = mix(q, vec3(0.03, 0.30, 0.95), stroke(x, 0.030, f));
                q = mix(q, vec3(0.75, 0.95, 1.0), stroke(x, 0.012, f));
                em += vec3(0.10, 0.55, 1.0) * stroke(x, 0.018, f) * (0.35 + 1.2 * aura);
            } else if (seat == 2) {
                z = 0.18 + 1.0 * noise(vec2(side * 30.0, 4.0)) * noise(vec2(side * 11.0, 9.0)) * 2.0 -
                    (top + 0.02) / 0.26;
                q = black * 1.5;
                q = mix(q, vec3(0.10, 0.62, 0.05), smoothstep(0.0, f * 6.0, z));
                q = mix(q, vec3(0.55, 1.0, 0.18), smoothstep(0.0, f * 6.0, z - 0.32));
                em += vec3(0.20, 0.95, 0.06) * smoothstep(0.0, f * 6.0, z) * (0.12 + aura);
            } else {
                vec2 r = vec2(side, p.y - 1.365);
                float ray = abs(fract(atan(r.y, r.x) * 14.0 / 6.2831853) - 0.5);
                z = (ray - 0.25) * length(r) * 0.45;
                q = mix(vec3(0.95, 0.52, 0.03), vec3(0.10, 0.045, 0.01), smoothstep(-f, f, z));
                em += vec3(1.0, 0.60, 0.08) * smoothstep(f, -f, z) * (0.06 + 0.8 * aura);
            }
            // the armhole: past the shoulder's end and near the arm. Trim along its edge, skin inside
            float hole = own ? 1.0 : max(0.168 - 0.034 * W - abs(p.x), length(vec2((p.y - 1.455) * 0.80, p.z)) - 0.086),
                  edge = smoothstep(f, -f, hole);
            q = mix(q, trim,
                    own ? ink_.g
                        : max(max(smoothstep(f, -f, -c - 0.013 + 0.007 * smoothstep(-0.01, -0.05, p.z)), edge),
                              smoothstep(f, -f, p.y - 0.998)));
            // the number, and on the back the name over it on a dark plate
            float s = back > 0.5 ? 1.0 : -1.0, half_ = 0.150 - 0.026 * W;
            vec2 no = vec2(p.x * s, p.y - (back > 0.5 ? 1.245 : 1.285)) / vec2(0.150, 0.1875) + 0.5;
            if (no.x > 0.0 && no.x < 1.0 && no.y > 0.0 && no.y < 1.0) {
                vec4 ink = textureLod(numbers, vec2((who + no.x) * 0.25, 1.0 - no.y), max(0.0, log2(f * 1700.0)));
                q = mix(q, black, ink.a);
                q = mix(q, vec3(0.90), ink.r);
                em *= 1.0 - ink.a;
            }
            if (back > 0.5) {
                vec2 u = vec2(p.x, 1.412 - p.y), c2 = abs(u) - vec2(half_ - 0.010, 0.030);
                float rim = length(max(c2, 0.0)) + min(max(c2.x, c2.y), 0.0) - 0.010, plate = smoothstep(f, -f, rim);
                if (plate > 0.0) {
                    vec2 at = vec2(u.x / (2.0 * half_) + 0.5, (clamp(u.y / 0.082 + 0.5, 0.03, 0.97) + who) * 0.25);
                    float ink =
                        smoothstep(0.12, 0.72, textureLod(names, at, max(0.0, log2(f * 256.0 / half_) - 0.5)).a);
                    q = mix(q, mix(vec3(0.012), team, smoothstep(-0.0040 - f, -0.0040 + f, rim)), plate);
                    em = em * (1.0 - plate) + vec3(0.42) * ink * plate;
                    q = mix(q, vec3(1.0), ink * plate);
                }
            }
            float r = own ? fold : crease(p.xy, back, lod - 1.0);
            q *= 1.0 + (own ? 0.30 : 0.55) * r;
            q += vec3(own ? 0.012 : 0.030) * max(0.0, r) + 0.004;
            n = own ? lean(n, r, ink_.b, 0.55) : normalize(n + vec3(0, 0.35 * r, 0));
            float in_ = smoothstep(0.003, -0.001, c);
            k = mix(k, q, in_ * smoothstep(-f, f, hole + 0.008));
            em *= in_;
        }
    } else if (m == 3 || m == 4) {
        float u = how.x * 6.2831853, v = clamp(how.y, 0.27, 0.76);
        float i2 = 0.5 + 0.45 * sin(u), front = smoothstep(-0.25, 0.25, -cos(u));
        k = mix(k, mix(skinOf(vec2(9.0 + i2, v), lod), skinOf(vec2(8.0 + i2, v), lod), front),
                smoothstep(0.02, 0.24, how.y));
        float band = abs(how.y - 0.725) - 0.030;
        if (band < f) {
            k = mix(k, team * (0.75 + 0.1 * sin(how.y * 1500.0)), smoothstep(f, -f, band));
            bare = band > 0.0;
        }
        dark = mix(1.0, 0.70, smoothstep(0.06, -0.02, how.y));
    } else if (m == 5 || m == 6) {
        k = skinOf(vec2(8.5 + 0.2 * how.x, 0.70), 3.5);
        dark = 1.0;
    } else if (m == 7 || m == 8) {
        float u = how.x * 6.2831853, i2 = 0.5 + 0.45 * sin(u), v = clamp(how.y, 0.49, 0.80);
        k = mix(skinOf(vec2(11.0 + i2, v), lod), skinOf(vec2(10.0 + i2, v), lod), smoothstep(-0.25, 0.25, -cos(u))) *
            1.2;
        dark = mix(0.62, 1.0, smoothstep(0.40, 0.52, how.y));
        if (how.y > 0.775) {
            float y = how.y - 0.78;
            vec3 s = white * (0.92 + 0.08 * sin(how.x * 420.0) * smoothstep(0.004, 0.0006, f));
            s = mix(s, team, max(stroke(y - 0.030, 0.008, f), stroke(y - 0.056, 0.004, f)));
            k = mix(k, s, smoothstep(-f, f, y));
            bare = y < 0.0;
        }
    } else if (m >= 9 && m <= 11) {
        bare = false;
        float r = own ? fold : crease(p.xy, back, lod - 1.0);
        k = deep;
        if (m > 9) {
            float u = own ? atan(abs(p.x) - 0.115, p.z) : (how.x - 0.5) * 6.2831853, y = own ? p.y - 0.5725 : (0.86 - how.y) * 0.465,
                  z = flames(u * 0.112 + (m == 10 ? 0.0 : 0.4), y - 0.012, 0.19, 5.0);
            k = fire(k, z, f, seat == 0 ? vec3(0.86, 0.07, 0.015) : team * 0.55,
                     seat == 0 ? vec3(1.0, 0.34, 0.02) : team,
                     seat == 0 ? vec3(1.0, 0.72, 0.10) : mix(team, vec3(1), 0.7));
            em += k * step(0.0, z) * (0.05 + aura * 0.8);
            k = mix(k, trim, own ? ink_.g : smoothstep(f, -f, y - 0.010));
            k = mix(k, trim * 0.8, own ? 0.0 : smoothstep(-f, f, p.y - 1.036));
            if (y < 0.0008 && !own) {
                k = black * 0.4;
                em *= 0.0;
            }
            dark = 1.0 - 0.45 * smoothstep(0.07, 0.01, abs(p.x)) * smoothstep(0.95, 0.84, p.y);
        }
        k *= 1.0 + (own ? 0.30 : 0.55) * r;
        k += vec3(own ? 0.012 : 0.030) * max(0.0, r) + 0.004;
        n = own ? lean(n, r, ink_.b, 0.85) : normalize(n + vec3(0.3 * r, 0, 0));
    } else if (m == 12 || m == 13) {
        bare = false;
        vec3 r = vec3(p.x - (m == 12 ? -1.0 : 1.0) * 0.182, p.y - 0.0865, p.z - 0.02);
        gloss = 0.16;
        k = vec3(0.74, 0.73, 0.72);
        if (how.y > 1.5) {
            float v = how.y - 2.0;
            k = mix(k, vec3(0.55), stroke(v - 0.50, 0.05, f * 12.0) * 0.4);
            k = mix(k, team * 0.9, smoothstep(0.80, 0.84, v));
            k = mix(k, black, smoothstep(0.965, 0.99, v));
        } else {
            float q = how.y, y = p.y;
            // the side: a wave of the side's colour; the toe cap; the sole
            float wave = r.y + 0.022 + 0.020 * sin(q * 7.0 + 0.6), top = smoothstep(0.30, 0.62, n.y);
            k = mix(k, team * 0.9, stroke(wave, 0.008, f) * smoothstep(0.10, 0.2, q) * smoothstep(0.80, 0.66, q));
            k = mix(k, vec3(0.52), stroke(q - 0.76 - 0.6 * r.y, 0.004, f * 3.4) * 0.8);
            k = mix(k, vec3(0.60), stroke(q - 0.20 + 0.4 * r.y, 0.004, f * 3.4) * 0.6);
            if (q > 0.36 && q < 0.72 && abs(how.x - 0.5) < 0.32) {  // laces
                float l = abs(fract(q * 17.0) - 0.5) / 17.0 * 0.294, tongue = smoothstep(0.32, 0.28, abs(how.x - 0.5));
                k = mix(k, vec3(0.40), tongue * 0.55);
                k = mix(k, vec3(0.92), smoothstep(0.0055 + f, 0.0055 - f, l) * tongue);
            }
            k = mix(k, vec3(0.74, 0.73, 0.72), smoothstep(0.955, 0.965, q));
            float sole = y - 0.030 - 0.008 * smoothstep(0.8, 1.0, q);
            k = mix(k, vec3(0.86), smoothstep(f, -f, sole));
            k = mix(k, vec3(0.35), stroke(sole, 0.0014, f) * smoothstep(0.985, 0.97, q));
            k = mix(k, team * 0.8, smoothstep(f, -f, sole + 0.019));
            if (sole < -0.019)
                em += team * (K > 2 ? 0.5 : 0.06) + team * aura;
        }
        dark = mix(0.72, 1.0, smoothstep(0.0, 0.12, p.y));
    } else if (m == 14) {
        bare = false;
        if (look > 2.5)
            k = vec3(0.016, 0.013, 0.012) * (1.0 + 1.2 * abs(sin(p.y * 260.0 + p.x * 90.0)));
        else
            k = skinOf(vec2((1.0 + (124.0 + p.x * 1080.0) / 256.0) * 4.0, (166.0 - (p.y - 1.693) * 1080.0) / 288.0),
                       lod);
        gloss = 0.10;
        dark = 1.0;
    } else {
        bare = false;
        k = m == 16 || how.y < 0.079 ? vec3(0.88) * (0.90 + 0.10 * noise(p.xy * 260.0 + p.z * 190.0))
                                     : vec3(0.72, 0.03, 0.03);
        dark = 1.0;
    }
    dark *= clamp(0.72 + how.z * 0.28, 0.0, 1.0);
    if (own)  // folds that look away: as if they just did not
        n = normalize(n - d * 1.5 * max(0.0, dot(n, d)));
    if (own && cloth) {  // its inside: dark, and nothing is printed there
        float inside = smoothstep(0.15, 0.45, dot(normalize(wn), d)) * (1.0 - ink_.g);
        k = mix(k, deep * 0.5, inside);
        em *= 1.0 - inside;
    }
    vec3 c = (soft ? skinLit(k, n, d, gloss) : lit(k, n, d, gloss)) * dark + em;
    if (own && cloth)  // it shines softly where it lies towards the light: the only thing to see on black
        c += (k * 0.5 + 0.045) * KEY * (m == 2 ? 0.085 : 0.17) * pow(max(0.0, dot(n, normalize(SUN - d))), 7.0) * dark;
    if (bare)  // light through skin
        c += k * vec3(0.85, 0.30, 0.16) * pow(max(0.0, 1.0 + dot(n, d)), 2.0) * dark * dark *
             (own ? 0.04 : 0.28);
    for (int j = 0; j < 8; j++) {
        vec4 h = j < 4 ? hA[j] : hC[j - 4];
        if (h.w < 0.01)
            break;
        vec3 l = h.xyz - wp;
        float e = dot(l, l);
        c += k * glowOf(j < 4 ? hB[j].w : hD[j - 4].w) * h.w * 1.3 * max(0.0, dot(n, l) / sqrt(e)) / (0.4 + e);
    }
    for (int j = 0; j < 4; j++)
        if (xA[j].w >= 0.0) {
            vec3 l = xA[j].xyz - wp;
            float e = dot(l, l);
            c += k * glowOf(xB[j].y + 2.0) * xB[j].x * 4.0 * exp(-xA[j].w * 5.0) *
                 (0.3 + max(0.0, dot(n, l) / sqrt(e))) / (0.3 + e);
        }
    if (hurt > 0.01) {
        float z = noise(p.xy * 9.0 + vec2(0, -cam[2].w * 5.0));
        c += vec3(1.5, 0.42, 0.10) * hurt * smoothstep(0.35, 0.8, z + hurt * 0.3) * 0.9;
    }
    if (aura > 0.01)
        c += team * aura * pow(max(0.0, 1.0 + dot(n, d)), 2.5) * 0.75;
    vec3 q = d / dot(d, cam[3].xyz);
    vec2 uv = vec2(dot(q, cam[1].xyz), dot(q, cam[2].xyz) * cam[1].w) / cam[0].w;
    fragColor = vec4(tone(c, uv), 1.0);
}
