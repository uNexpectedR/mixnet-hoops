#version 440
#extension GL_GOOGLE_include_directive : enable
// The place around the hoop: sky, city, stands, sea, the painted ground, the post. Nothing in it moves by itself, so it
// is painted again only when the camera moves, and then once more with many rays a pixel. Build with court/build.sh.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float court;
    float rays;   // a pixel
    float first;  // … counted from here: the pictures of several passes are laid over each other
    float racks;  // the ball racks are out
    mat4 cam;
};

#include "common.glsl"
// how much the ground here gives back of what stands around it; … and now we are looking at that
float shine;
bool MIRROR = false;

// ---- behind everything
vec3 city(vec3 c, vec3 d, float px) {
    float h = d.y, az = atan(d.x, -d.z);
    for (int l = 0; l < 3; l++) {  // three rows deep
        float fl = float(l), w = (K == 3 ? 0.125 : 0.085) - (K == 3 ? 0.020 : 0.016) * fl, a = az / w + fl * 7.3 + 60.0,
              id = floor(a), u = fract(a), k = hash(vec2(id, fl + 3.0));
        float top = ((K == 3 ? 0.24 : 0.125) - (K == 3 ? 0.055 : 0.032) * fl) * (0.35 + 0.9 * k * k) + 0.012,
              e = px / w;
        if (k > 0.72)
            top += 0.02 * step(abs(u - 0.5), 0.2);
        float in_ =
            smoothstep(-px, px, top - h) * smoothstep(0.0, 2.0 * e, u - 0.03) * smoothstep(0.0, 2.0 * e, 0.97 - u);
        if (in_ <= 0.0)
            continue;
        vec3 b = K == 3 ? mix(vec3(0.050, 0.020, 0.085), vec3(0.006, 0.006, 0.018), fl / 2.0) * (0.8 + 0.4 * k)
                        : mix(vec3(0.17, 0.045, 0.12), vec3(0.014, 0.010, 0.040), fl / 2.0) * (0.8 + 0.4 * k);
        b += (K == 3 ? vec3(0.30, 0.05, 0.38) : vec3(0.5, 0.16, 0.08)) * smoothstep(0.06, 0.0, h) * 0.35;
        vec2 g = vec2(u * floor(6.0 + 5.0 * k), h * (140.0 + 40.0 * fl)), q = floor(g), f = fract(g);
        float on = step(K == 3 ? 0.70 : 0.62, hash(q + vec2(id * 13.0, fl * 31.0)));
        float ww = smoothstep(0.2, 0.3, f.x) * smoothstep(0.8, 0.7, f.x) * smoothstep(0.22, 0.34, f.y) *
                   smoothstep(0.86, 0.74, f.y);
        b += on * ww *
             mix(vec3(1.0, 0.62, 0.22), vec3(0.55, 0.75, 1.0), step(K == 3 ? 0.5 : 0.86, hash(q * 1.7 + id))) *
             (0.25 + 0.35 * fl / 2.0) * step(h, top - 0.008);
        // a sign on the wall: a frame, and strokes that mean nothing
        if (K == 3 && l > 0 && hash(vec2(id, fl + 40.0)) > 0.35) {
            float j = hash(vec2(id, fl + 41.0)), hi = top * (0.60 + 0.3 * j), lo = hi - top * 0.45,
                  cx = 0.3 + 0.4 * hash(vec2(id, 43.0));
            vec2 s = vec2((u - cx) / 0.13, (h - lo) / (hi - lo));
            vec3 k3 = j < 0.33   ? vec3(1.0, 0.08, 0.55)
                      : j < 0.66 ? vec3(0.05, 0.80, 1.0)
                      : j < 0.85 ? vec3(1.0, 0.55, 0.06)
                                 : vec3(0.45, 0.15, 1.0);
            float away = length(max(abs(vec2(s.x, s.y * 2.0 - 1.0)) - 1.0, 0.0) * vec2(0.13 * w, (hi - lo) * 0.5));
            b += k3 * 0.22 * exp(-away * 90.0);
            if (abs(s.x) < 1.0 && s.y > 0.0 && s.y < 1.0) {
                vec2 z = vec2(s.x * 0.5 + 0.5, s.y * 5.0), y = fract(z), m = floor(z);
                float r = hash(m + id * 7.0), frame = max(step(0.90, abs(s.x)), step(0.97, abs(s.y * 2.0 - 1.0))),
                      ink = step(0.18, y.y) * step(y.y, 0.82) * step(abs(s.x), 0.7) *
                            max(max(step(abs(y.y - 0.3), 0.06), step(abs(y.y - 0.68), 0.06) * step(0.3, r)),
                                max(step(abs(y.x - 0.35), 0.06) * step(0.5, fract(r * 7.0)),
                                    step(abs(y.x - 0.66), 0.06) * step(0.4, fract(r * 13.0))));
                b = mix(b, vec3(0.02), 0.6) + k3 * (max(frame, ink) * 1.7 + 0.14);
            }
        }
        c = mix(c, b, in_);
    }
    return c;
}

vec3 sky(vec3 d, float px) {
    float h = d.y, az = atan(d.x, -d.z);
    if (K == 1) {  // under the roof: beams, and lamps in rows
        vec3 c = mix(FOG * 1.6, vec3(0.004, 0.005, 0.011), smoothstep(0.0, 0.5, h));
        if (h < 0.02)
            return c;
        vec3 p = cam[0].xyz + d * (15.0 - cam[0].y) / h;
        if (abs(p.x) > 30.0 || abs(p.z) > 34.0)
            return c;
        float f = px * (15.0 - cam[0].y) / h / max(h, 0.05);
        if (MIRROR)
            f = max(f, 0.9);
        vec2 g = vec2(p.x / 3.4, p.z / 5.2), m = abs(fract(g) - 0.5) * vec2(3.4, 5.2);
        c += vec3(0.030, 0.033, 0.050) * max(stroke(m.y - 2.5, 0.09, f), stroke(m.x - 1.6, 0.04, f));
        float e = max(m.x - 0.62, m.y - 0.34), on = step(length(p.xz * vec2(1.0, 0.8)), 17.0);
        c += vec3(1.0, 0.95, 0.86) * on * (3.4 * smoothstep(f * 0.6, -f * 0.6, e) + 0.20 * exp(-max(e, 0.0) * 2.6));
        return c;
    }
    if (K == 2) {  // late sun over the sea
        vec3 c = mix(vec3(1.02, 0.62, 0.38), vec3(0.24, 0.46, 0.78), smoothstep(-0.02, 0.17, h));
        c = mix(c, vec3(0.045, 0.19, 0.56), smoothstep(0.08, 0.55, h));
        c += vec3(1.0, 0.42, 0.12) * 0.42 * exp(-pow(az + 0.55, 2.0) * 2.0 - max(h, 0.0) * 7.0);
        float a = az + 0.55, r = length(vec2(a, h - 0.085));
        c = mix(c, vec3(1.25, 0.62, 0.20), 0.75 * exp(-r * 9.0));
        c = mix(c, vec3(2.6, 1.55, 0.50), smoothstep(0.036 + px, 0.036 - px, r));
        vec2 q = vec2(az * 3.6 + 2.0, h * 13.0);
        float n = noise(q) * 0.5 + noise(q * 2.3 + 4.0) * 0.28 + noise(q * 5.1 + 9.0) * 0.14 + noise(q * 11.0) * 0.08;
        float cl = smoothstep(0.56, 0.80, n) * smoothstep(0.05, 0.16, h) * smoothstep(0.75, 0.25, h) *
                   smoothstep(0.04, 0.20, r);
        c = mix(c, mix(vec3(1.05, 0.62, 0.46), vec3(1.0, 0.88, 0.80), smoothstep(0.52, 0.85, n)), cl * 0.62);
        float isle = 0.030 * noise(vec2(az * 7.0, 1.0)) + 0.012 * noise(vec2(az * 31.0, 2.0)) - 0.012;
        c = mix(c, vec3(0.34, 0.27, 0.36),
                smoothstep(-px, px, isle * smoothstep(0.35, 0.7, noise(vec2(az * 1.7 + 3.0, 5.0))) * 1.6 - h) *
                    step(0.0, h));
        return c;
    }
    if (K == 3) {
        vec3 c = mix(vec3(0.20, 0.040, 0.26), vec3(0.010, 0.008, 0.030), smoothstep(-0.02, 0.42, h));
        c += vec3(0.02, 0.10, 0.16) * exp(-pow(az - 0.7, 2.0) * 2.0 - max(h, 0.0) * 5.0);
        vec2 q = vec2(az * 3.0, h * 9.0);
        c *= 0.75 + 0.5 * (noise(q) * 0.6 + noise(q * 2.7) * 0.4);
        return city(c, d, px);
    }
    if (K == 4) {  // smoke lit from below, a mountain with its mouth open, teeth of rock along the shore
        vec3 c = mix(vec3(0.150, 0.022, 0.008), vec3(0.012, 0.005, 0.010), smoothstep(-0.02, 0.34, h));
        vec2 z = vec2(az, h) - PEAK, q = vec2(az * 2.6 + h * 1.2, h * 5.0);
        float n = noise(q) * 0.5 + noise(q * 2.2 + 3.0) * 0.28 + noise(q * 4.7 + 8.0) * 0.14 + noise(q * 9.9) * 0.08,
              near = exp(-length(z * vec2(0.9, 1.0)) * 6.5);
        c += vec3(0.62, 0.12, 0.018) * near;
        float cloud = smoothstep(0.42, 0.78, n);
        c = mix(c,
                vec3(0.020, 0.010, 0.012) + vec3(0.95, 0.20, 0.03) * near * (0.35 + 0.9 * smoothstep(0.75, 0.45, n)) +
                    vec3(0.05, 0.010, 0.006) * smoothstep(0.4, 0.0, h),
                cloud * 0.88);
        float plume = smoothstep(0.022 + 0.60 * max(z.y, 0.0), 0.0,
                                 abs(z.x - 0.45 * z.y * z.y - 0.06 * (noise(vec2(z.y * 9.0, 2.0)) - 0.5))) *
                      smoothstep(-0.01, 0.05, z.y),
              pn = noise(z * 17.0 + vec2(0, 3.0)) * 0.6 + noise(z * 39.0) * 0.4;
        c = mix(c,
                mix(vec3(0.030, 0.014, 0.013), vec3(1.0, 0.26, 0.04), exp(-max(z.y, 0.0) * 13.0) * (0.35 + 0.9 * pn)),
                plume * (0.45 + 0.5 * pn));
        for (int l = 1; l >= 0; l--) {
            float back = float(l), a2 = l == 0 ? az - PEAK.x : az - 0.36, wide = l == 0 ? 0.40 : 0.34,
                  top = l == 0 ? PEAK.y : 0.050, r = abs(a2),
                  side = top * (1.0 - smoothstep(0.0, wide, pow(r / wide, 0.80) * wide)) +
                         0.007 * (noise(vec2(az * 26.0, back)) - 0.5) + 0.004 * (noise(vec2(az * 90.0, back)) - 0.5);
            if (l == 0)
                side = min(side, top - 0.007 + 14.0 * r * r);
            float in_ = smoothstep(-px, px, side - h);
            if (in_ <= 0.0)
                continue;
            float g = noise(vec2(az * 40.0, h * 26.0)) * 0.6 + noise(vec2(az * 95.0, h * 60.0)) * 0.4;
            vec3 k = mix(vec3(0.034, 0.014, 0.014), vec3(0.075, 0.022, 0.014), g) * (l == 0 ? 1.0 : 1.5) +
                     vec3(0.10, 0.016, 0.005) * smoothstep(0.05, 0.0, h);
            if (l == 0) {
                float run = (top - h) / top;
                for (int j = 0; j < 5; j++) {
                    float fj = float(j), to = (fj - 2.0) * 0.075 + 0.02 * sin(fj * 9.0),
                          x = a2 - to * pow(run, 1.25) - 0.012 * (noise(vec2(run * 9.0, fj * 5.0)) - 0.5) * run * 3.0,
                          w = (0.0016 + 0.0024 * run) * (0.6 + 0.8 * noise(vec2(run * 14.0, fj)));
                    float e = abs(x), on = step(run, 0.72 + 0.28 * hash(vec2(fj, 2.0)));
                    k += (vec3(1.5, 0.42, 0.06) * smoothstep(w + px, w - px, e) +
                          vec3(0.50, 0.07, 0.01) * exp(-e * 190.0)) *
                         on * (1.0 - 0.45 * run);
                }
                k += vec3(0.9, 0.20, 0.03) * exp(-run * 16.0);
            }
            c = mix(c, k, in_);
        }
        float teeth = 0.006 + 0.022 * pow(noise(vec2(az * 9.0, 4.0)), 2.0) +
                      0.014 * abs(fract(az * 7.0 + 0.3 * noise(vec2(az * 13.0, 1.0))) - 0.5);
        return mix(c, vec3(0.022, 0.010, 0.010) + vec3(0.30, 0.040, 0.006) * smoothstep(0.012, 0.0, h),
                   smoothstep(-px, px, teeth - h) * step(0.0, h));
    }
    vec3 c = mix(vec3(0.95, 0.30, 0.10), vec3(0.36, 0.075, 0.24), smoothstep(-0.02, 0.17, h));
    c = mix(c, vec3(0.018, 0.018, 0.095), smoothstep(0.08, 0.50, h));
    c += vec3(1.0, 0.45, 0.15) * 0.55 * exp(-pow(az - 0.42, 2.0) * 3.0 - max(h, 0.0) * 9.0);
    float n = noise(vec2(az * 3.0, h * 22.0)) * 0.6 + noise(vec2(az * 9.0 + 3.0, h * 60.0)) * 0.4;
    c = mix(c, c * 0.55 + vec3(0.40, 0.12, 0.16),
            smoothstep(0.52, 0.86, n) * smoothstep(0.03, 0.12, h) * smoothstep(0.55, 0.2, h) * 0.75);
    vec2 s = vec2(az * 90.0, h * 90.0), id = floor(s);
    float r = hash(id);
    if (r > 0.985)
        c += vec3(0.8, 0.85, 1.0) * smoothstep(0.16, 0.0, length(fract(s) - 0.5)) * smoothstep(0.3, 0.6, h) *
             (r - 0.985) * 60.0;
    return city(c, d, px);
}

// ---- the ground
float post_shade(vec3 p) {
    vec3 q = p + SUN * ((-0.47 - p.z) / SUN.z);
    float s = 1.0;
    if (q.y > 0.0 && SUN.z * (-0.47 - p.z) > 0.0)
        s = 1.0 - 0.5 * smoothstep(1.2, 1.0, abs(q.x)) * smoothstep(0.78, 0.55, abs(q.y - 3.5));
    vec2 a = p.xz - vec2(0, -2.92), l = -normalize(SUN.xz);
    float k = dot(a, l), w = abs(a.x * l.y - a.y * l.x);
    if (k > 0.0 && k < 3.75 * length(SUN.xz) / SUN.y)
        s *= 1.0 - 0.55 * smoothstep(0.15 + k * 0.05, 0.07, w);
    return s;
}

// The sea round the beach. Waves are a dozen trains of sharp crests, each a little shorter and quicker than the last;
// what is finer than a pixel is left out and makes the surface duller instead, so nothing glitters that shouldn't.
// cam[2].w: seconds.
float shoreline(vec3 p, float r) {
    float a = p.z / r;
    return mix(18.5, 26.0, smoothstep(-0.80, 0.25, a)) + 2.4 * noise(p.xz / r * 2.6 + 11.0) + 0.7 * noise(p.xz * 0.30);
}

vec3 swell(vec2 p, float f, float time) {  // -> slope x, slope z, how high 0-1
    vec2 g = vec2(0);
    float h = 0.0, all = 0.0, k = 0.55, a = 1.0, w = 0.9, turn = 0.4;
    for (int i = 0; i < 13; i++) {
        float seen = clamp(1.6 - f * k * 0.55, 0.0, 1.0);
        if (seen <= 0.0) {
            all += a * 4.0 * (1.0 - pow(0.8, float(13 - i)));
            h += 0.46 * a * 4.0 * (1.0 - pow(0.8, float(13 - i)));
            break;
        }
        vec2 to = vec2(sin(turn), cos(turn));
        float x = dot(p, to) * k + time * w, e = exp(sin(x) - 1.0), c = e * cos(x);
        g += to * c * k * a * seen;
        h += e * a;
        all += a;
        p -= to * c * a * 0.22;
        a *= 0.80;
        k *= 1.34;
        w *= 1.16;
        turn += 2.39;
    }
    return vec3(g / all, h / all);
}

// The breakers: how high they stand at a place, how far through one it is (0 its foot towards the beach, 0.11 the
// crest, then its back), how strong
vec3 breaker(vec3 p, float s, float time) {
    float x = s / 9.5 + time * 0.098 + 0.60 * noise(p.xz * 0.060 + 3.0), b = fract(x), id = floor(x),
          strong = smoothstep(26.0, 9.0, s) * smoothstep(-0.8, 2.6, s) *
                   smoothstep(0.18, 0.62, noise(p.xz / length(p.xz) * 6.0 + id * 3.7) + 0.22);
    return vec3(strong * smoothstep(0.0, 0.11, b) * exp(-max(b - 0.11, 0.0) * 6.0) * smoothstep(1.0, 0.8, b), b,
                strong);
}

vec3 sea(vec3 p, vec3 d, float t, float px, float r, float line) {
    float time = cam[2].w, s = r - line,
          lap = 0.75 * sin(time * 0.62 + 5.0 * noise(p.xz / r * 4.0 + 5.0)) + 0.35 * sin(time * 0.41 + 2.0);
    const float TALL = 0.95;
    vec3 w3 = breaker(p, s, time);
    if (s > -0.5 && s < 34.0 && t < 95.0) {  // they stand up: along the ray to the first one in the way
        float back = min(TALL / max(-d.y, 0.02), 26.0), was = TALL;
        vec3 q0 = p - d * back;
        float line0 = shoreline(q0, length(q0.xz)), line1 = line;
        for (int i = 1; i <= 14; i++) {
            vec3 q = p - d * back * (1.0 - float(i) / 14.0);
            float qs = length(q.xz) - mix(line0, line1, float(i) / 14.0);
            if (qs < -0.8 || qs > 26.0) {
                q0 = q;
                was = q.y;
                continue;
            }
            vec3 b3 = breaker(q, qs, time);
            float gap = q.y - b3.x * TALL;
            if (gap <= 0.0) {
                for (int j = 0; j < 4; j++) {
                    p = (q0 + q) * 0.5;
                    r = length(p.xz);
                    s = r - mix(line0, line1, (float(i) - 0.5) / 14.0);
                    w3 = breaker(p, s, time);
                    if (p.y < w3.x * TALL)
                        q = p;
                    else
                        q0 = p;
                }
                break;
            }
            q0 = q;
            was = gap;
        }
    }
    float f = px * t / max(abs(d.y), 0.03) * 0.6, edge = s - lap, near = smoothstep(70.0, 20.0, t), b = w3.y,
          strong = w3.z;
    vec2 out_ = p.xz / r;
    vec3 sand = vec3(0.50, 0.330, 0.190) * (0.86 + 0.28 * noise(p.xz * 1.3) + 0.12 * (noise(p.xz * 9.0) - 0.5)) *
                (1.0 + (noise(p.xz * 46.0) - 0.5) * 0.4 * smoothstep(0.05, 0.008, f));
    float wet = smoothstep(-3.4, -1.2, s + 0.5 * noise(p.xz * 0.8));
    vec3 light = AMB * 1.4 + KEY * 0.88, lie = sand * light * (1.0 - 0.58 * wet);
    if (wet > 0.0 && edge < 6.0)
        lie = mix(lie, sky(normalize(vec3(d.x, max(0.03, -d.y), d.z)), 0.02),
                  wet * (0.06 + 0.42 * pow(1.0 - abs(d.y), 4.0)));
    if (edge < -0.30)
        return lie;
    float front = smoothstep(0.0, 0.03, b) * smoothstep(0.115, 0.085, b) * strong,
          crest = smoothstep(0.075, 0.105, b) * smoothstep(0.24, 0.12, b) * strong;
    vec3 w = swell(p.xz, f, time * 1.25);
    vec2 g = w.xy * 0.66 * mix(0.35, 1.0, smoothstep(0.0, 9.0, s)) * (1.0 - 0.85 * front) +
             out_ * (front * 1.5 - 0.35 * w3.x * step(0.11, b));
    vec3 n = normalize(vec3(-g.x, 1.0, -g.y));
    float face = max(0.0, dot(n, -d)), dull = clamp(f * 0.45, 0.0, 1.0),
          F = min(0.02 + 0.98 * pow(1.0 - mix(face, 0.30, dull * 0.55), 5.0),
                  mix(0.46, 0.78, smoothstep(45.0, 160.0, t))) *
              (1.0 - 0.75 * front);
    vec3 m = reflect(d, n);
    m.y = abs(m.y) + 0.015 + 0.10 * dull;
    vec3 up = sky(normalize(m), 0.02 + dull * 0.05);
    // light through the crests
    float deep = max(0.0, edge) * 0.11;
    vec3 body = mix(vec3(0.045, 0.52, 0.50), vec3(0.006, 0.225, 0.330), smoothstep(0.2, 2.4, deep));
    body = mix(body, vec3(0.004, 0.085, 0.205), smoothstep(2.0, 6.5, deep));
    body *= 0.62 + 0.80 * w.z;
    body = mix(body,
               mix(vec3(0.003, 0.085, 0.125), vec3(0.030, 0.430, 0.400),
                   smoothstep(0.010, 0.100, b + 0.02 * noise(p.xz * 0.9))) *
                   (0.85 + 0.3 * noise(p.xz * vec2(1.6))),
               front * 0.92);
    body += vec3(0.02, 0.22, 0.18) * smoothstep(0.45, 0.9, w.z) * near * 0.5;
    vec3 c = mix(mix(lie, body, 1.0 - exp(-deep * 4.5)), up, F);
    // the sun's road
    vec3 sun = normalize(vec3(-0.5227, 0.0850, -0.8525));
    float hit = max(0.0, dot(reflect(d, n), sun));
    c += vec3(1.7, 1.02, 0.52) * (pow(hit, mix(420.0, 40.0, dull)) * mix(2.6, 0.45, dull) + 0.07 * pow(hit, 12.0)) *
         (1.0 - front);
    vec2 q = p.xz * 1.15 + g * 0.5 + out_ * time * 0.10;
    q += 0.55 * vec2(noise(q * 0.9 + time * 0.10), noise(q * 0.9 + 7.0 - time * 0.08));
    float web = min(abs(noise(q) - 0.5), abs(noise(q * 2.1 + 5.0) - 0.5) * 1.3),
          lace = smoothstep(0.13 + f * 0.3, 0.015, web), torn = noise(p.xz * 3.4 + time * 0.2);
    // it tumbles down its front, further in some places
    float rag = noise(p.xz * 2.6 + vec2(0, time * 0.9)) * 0.6 + noise(p.xz * 6.1 - vec2(time * 1.3, 0)) * 0.4,
          lip = 0.100 - 0.066 * smoothstep(0.30, 0.90, noise(p.xz * 0.34 + time * 0.16)) - 0.034 * (rag - 0.35),
          spill = smoothstep(lip - 0.004, lip + 0.020, b) * smoothstep(0.30, 0.13, b + 0.10 * torn) * strong;
    float foam = spill * 1.25 + lace * strong * smoothstep(0.75, 0.12, b) * step(0.11, b) * 0.9 +
                 lace * 0.60 * smoothstep(4.0, 0.2, edge) +
                 smoothstep(0.42, 0.05, abs(edge - 0.02)) * (0.60 + 0.40 * torn) +
                 0.30 * smoothstep(0.80, 0.97, w.z) * near * smoothstep(0.45, 0.8, torn);
    // it's a tumble, not a sheet: lit on top, blue in its hollows
    float puff = noise(p.xz * 2.2 + vec2(time * 0.5, 0)) * 0.5 + noise(p.xz * 5.3 - time * 0.7) * 0.32 +
                 noise(p.xz * 12.0) * 0.18,
          under = mix(1.0, smoothstep(0.0, 0.10, b) * 0.40 + 0.60, front);
    c = mix(c, mix(vec3(0.44, 0.56, 0.66), vec3(1.06, 0.98, 0.91), smoothstep(0.22, 0.62, puff)) * under,
            clamp(foam, 0.0, 1.0) * 0.94);
    return mix(lie, c, smoothstep(-0.30, 0.06, edge));
}

vec3 ground(vec3 p, float t, vec3 d, float px) {
    float f = px * t / pow(max(abs(d.y), 0.02), 0.6), r = length(p.xz), x = abs(p.x);
    shine = 0.0;
    vec3 out_, wide, arc, key, chalk = vec3(0.80, 0.80, 0.86);
    float line = 99.0;
    if (K == 2 && r > 13.0) {
        line = shoreline(p, r);
        if (r > line - 6.5)
            return sea(p, d, t, px, r, line);
    }
    if (K == 4 && slab(p) > 0.0) {  // the lake: crust, and what glows between
        vec2 q = p.xz * 0.55;
        float e = slab(p), n = noise(q) * 0.52 + noise(q * 2.3 + 3.0) * 0.30 + noise(q * 5.3) * 0.18, v = abs(n - 0.5),
              hot = smoothstep(0.075, 0.0, v), pool = smoothstep(0.60, 0.74, n);
        float calm = smoothstep(80.0, 14.0, t);
        vec3 c = vec3(0.016, 0.009, 0.009) * (0.6 + 1.0 * noise(p.xz * 4.0)) +
                 vec3(0.13, 0.014, 0.003) * smoothstep(0.20, 0.0, v);
        c = mix(c, vec3(0.85, 0.14, 0.012), max(hot * hot * hot * (0.35 + 0.65 * calm), pool * 0.55));
        c = mix(c, vec3(1.7, 0.80, 0.16), smoothstep(0.016, 0.0, v) * 0.7 * calm);
        return c + vec3(1.0, 0.22, 0.03) * exp(-e * 6.0) * 0.8;
    }
    if (K == 1) {  // boards, a hand wide
        vec2 g = vec2(p.x / 0.115, 0);
        float id = floor(g.x);
        g.y = p.z / 1.7 + hash(vec2(id, 1.0)) * 9.0;
        float k = hash(vec2(id, floor(g.y))), grain = noise(vec2(p.x * 60.0, p.z * 3.0 + k * 50.0)),
              near = smoothstep(0.06, 0.01, f);
        vec3 w = mix(vec3(0.44, 0.215, 0.075), vec3(0.56, 0.30, 0.115), k) *
                 (1.0 - 0.16 * near + 0.32 * (grain - 0.5) * near);
        w *= 1.0 - 0.45 * near *
                       max(stroke(min(fract(g.x), 1.0 - fract(g.x)) * 0.115, 0.0014, f),
                           stroke(min(fract(g.y), 1.0 - fract(g.y)) * 1.7, 0.0014, f));
        wide = w;
        arc = w * vec3(0.80, 0.70, 0.62);
        key = mix(w, vec3(0.012, 0.040, 0.17), 0.90);
        out_ = mix(w, vec3(0.010, 0.022, 0.085), 0.92);
        chalk = vec3(0.86);
    } else if (K == 2) {
        out_ = vec3(0.50, 0.330, 0.190) * (0.86 + 0.28 * noise(p.xz * 1.3) + 0.12 * (noise(p.xz * 9.0) - 0.5));
        wide = vec3(0.025, 0.300, 0.345);
        arc = vec3(0.045, 0.430, 0.430);
        key = vec3(0.900, 0.225, 0.110);
        chalk = vec3(0.95, 0.92, 0.84);
    } else if (K == 3) {
        out_ = vec3(0.010, 0.010, 0.017);
        wide = vec3(0.012, 0.012, 0.024);
        arc = vec3(0.016, 0.010, 0.034);
        key = vec3(0.034, 0.008, 0.036);
    } else if (K == 4) {
        out_ = vec3(0.026, 0.022, 0.023);
        wide = vec3(0.034, 0.027, 0.028);
        arc = vec3(0.030, 0.021, 0.022);
        key = vec3(0.050, 0.014, 0.010);
    } else {
        out_ = vec3(0.026, 0.024, 0.042);
        wide = mix(vec3(0.015, 0.12, 0.19), vec3(0.02, 0.055, 0.16), smoothstep(0.0, 12.0, p.z));
        arc = mix(vec3(0.20, 0.05, 0.44), vec3(0.05, 0.09, 0.50), smoothstep(-1.0, 7.0, p.z));
        key = mix(vec3(0.72, 0.07, 0.24), vec3(0.42, 0.04, 0.34), smoothstep(-1.5, 4.3, p.z));
    }
    float ek = max(x - 2.45, p.z - 4.225), ea = p.z < 2.70 ? x - 6.35 : r - 6.9,
          ec = max(x - 7.5, max(-1.575 - p.z, p.z - 12.4));
    if (p.z > 2.70 && p.z < 2.80)
        ea = max(x - 6.35, r - 6.9);
    vec3 c = mix(out_, wide, smoothstep(f, -f, ec));
    c = mix(c, arc, smoothstep(f, -f, max(ea, ec)));
    c = mix(c, key, smoothstep(f, -f, max(ek, ec)));
    if (K != 1) {
        float g = noise(p.xz * 46.0) * 0.6 + noise(p.xz * 130.0) * 0.4;
        c *= 1.0 + (g - 0.5) * 0.5 * smoothstep(0.05, 0.008, f) + (noise(p.xz * 0.9) - 0.5) * 0.28;
    }
    if (K == 0) {
        float crack = abs(noise(p.xz * 1.1) - 0.5) + 0.10 * noise(p.xz * 7.0);
        c *= 1.0 - 0.16 * smoothstep(0.055, 0.045, crack) * smoothstep(0.03, 0.006, f);
    }
    float ft = length(p.xz - vec2(0, 4.225)) - 1.8, mid = length(p.xz - vec2(0, 12.4)) - 1.8, under = r - 1.25;
    float three = stroke(ea, 0.045, f), lane = max(stroke(ek, 0.04, f), stroke(ft, 0.04, f) * step(4.2, p.z)),
          rest = max(stroke(ec, 0.045, f), 0.0);
    if (ec > 0.0) {
        three = 0.0;
        lane = 0.0;
    } else
        rest = max(rest, max(stroke(under, 0.035, f) * step(0.0, p.z), stroke(mid, 0.04, f)));
    float s = post_shade(p),
          lamps = K == 2   ? 0.92
                  : K == 1 ? 0.62 + 0.55 * exp(-r * r * 0.007)
                           : 0.55 + 0.75 * exp(-r * r * 0.011),
          wear = 0.86 + 0.14 * noise(p.xz * 30.0);
    if (K == 3) {  // the lines are tubes of light under the wet ground
        float pool = smoothstep(0.42, 0.66, noise(p.xz * 0.55) * 0.65 + noise(p.xz * 1.9 + 7.0) * 0.35);
        shine = (0.30 + 0.55 * pool) * smoothstep(-6.4, -5.6, p.z) * smoothstep(18.4, 17.6, x) *
                smoothstep(19.4, 18.6, p.z);
        c *= (AMB * 1.4 + KEY * 1.4 * lamps * s) * (1.0 - 0.4 * pool);
        vec3 a = vec3(0.04, 0.72, 1.0), b = vec3(1.0, 0.07, 0.52);
        float in_ = step(ec, 0.0);
        c += a * (three * 2.4 + (0.20 * exp(-abs(ea) * 7.0) + 0.035 * exp(-abs(ea) * 1.3)) * in_) +
             b * (lane * 2.4 + (0.20 * exp(-abs(ek) * 7.0) + 0.05 * exp(-abs(ek) * 1.4)) * in_) +
             vec3(0.42, 0.16, 1.0) * (rest * 1.9 + 0.13 * exp(-abs(ec) * 6.0));
        return c;
    }
    // cracked rock with fire under it, painted flames round the arc and in the lane, a burning ball at midcourt; the
    // lines glow
    if (K == 4) {
        float g = noise(p.xz * 5.0) * 0.6 + noise(p.xz * 13.0) * 0.4;
        c *= 0.7 + 0.6 * g;
        float in_ = step(ec, 0.0), a2 = atan(p.x, p.z), v = ea / 1.25,
              w2 = 0.12 + 1.05 * noise(vec2(a2 * 13.0 + 0.5 * sin(v * 5.0), v * 0.9 + 3.0)) - v, aa = f * 2.2 + 0.012;
        float worn = 0.55 + 0.45 * smoothstep(0.30, 0.55, noise(p.xz * 3.1) * 0.6 + noise(p.xz * 11.0) * 0.4);
        if (ea > 0.0 && p.z > -1.5) {
            c = mix(c, vec3(0.150, 0.010, 0.005), smoothstep(0.0, aa, w2) * in_);
            c = mix(c, vec3(0.46, 0.055, 0.006), smoothstep(0.0, aa, w2 - 0.34) * in_ * worn);
            c = mix(c, vec3(0.80, 0.27, 0.020), smoothstep(0.0, aa, w2 - 0.80) * in_ * worn);
        }
        if (ek < 0.0) {
            float u = (p.z + 1.575) / 4.4,
                  w3 = 0.16 + 1.05 * noise(vec2(p.x * 2.1 + 0.4 * sin(u * 6.0), u * 1.1 + 7.0)) - u;
            c = mix(c, vec3(0.170, 0.011, 0.005), smoothstep(0.0, aa, w3));
            c = mix(c, vec3(0.50, 0.060, 0.006), smoothstep(0.0, aa, w3 - 0.30) * worn);
            c = mix(c, vec3(0.66, 0.19, 0.013), smoothstep(0.0, aa, w3 - 0.78) * worn);
        }
        {
            vec2 q = (p.xz - vec2(0, 10.35)) * vec2(1.0, -1.0);
            float e = length(q);
            if (e < 3.2) {
                float up = q.y, w4 = 1.42 +
                                     0.95 * max(0.0, up) *
                                         (0.35 + 0.9 * noise(vec2(q.x * 2.6 + 0.35 * sin(up * 3.0), up * 0.7 + 1.0))) -
                                     e * (1.0 + 0.10 * abs(q.x));
                c = mix(c, vec3(0.20, 0.012, 0.005), smoothstep(0.0, aa, w4));
                c = mix(c, vec3(0.58, 0.080, 0.007), smoothstep(0.0, aa, w4 - 0.17) * worn);
                c = mix(c, vec3(0.90, 0.36, 0.028), smoothstep(0.0, aa, w4 - 0.36) * worn);
                float b = smoothstep(1.02 + f, 1.02 - f, e);
                vec3 k = vec3(0.72, 0.15, 0.015);
                float seam = max(max(stroke(q.x, 0.035, f), stroke(q.y, 0.035, f)),
                                 max(stroke(length(q - vec2(1.25, 0)) - 0.86, 0.035, f),
                                     stroke(length(q + vec2(1.25, 0)) - 0.86, 0.035, f)));
                k = mix(k, vec3(0.020, 0.012, 0.012), clamp(max(seam, stroke(e - 0.99, 0.045, f)), 0.0, 1.0));
                c = mix(c, k, b);
            }
        }
        shine = 0.20;
        c *= AMB * 1.4 + KEY * 0.96 * lamps * s;
        float n1 = noise(p.xz * 0.8 + 11.0) * 0.65 + noise(p.xz * 2.3) * 0.35, deep = smoothstep(-3.2, 0.2, slab(p)),
              wide2 = 0.004 + 0.030 * deep, cr = abs(n1 - 0.5);
        c = mix(c, vec3(0.006), smoothstep(wide2 + 0.02, wide2, cr) * 0.7 * (0.25 + deep));
        c += (vec3(1.5, 0.36, 0.04) * smoothstep(wide2, 0.0, cr) + vec3(0.42, 0.05, 0.005) * exp(-cr * 26.0)) * deep;
        c += vec3(0.9, 0.18, 0.02) * exp(min(0.0, slab(p)) * 3.0) * 0.6;
        vec3 a3 = vec3(1.0, 0.30, 0.03);
        c += a3 * (three * 2.6 + 0.22 * exp(-abs(ea) * 7.0) * in_) +
             vec3(1.0, 0.10, 0.02) * (lane * 2.2 + 0.18 * exp(-abs(ek) * 7.0) * in_) +
             vec3(1.0, 0.20, 0.02) * (rest * 1.5 + 0.10 * exp(-abs(ec) * 6.0));
        for (int i = 0; i < 4; i++)
            c += vec3(1.0, 0.34, 0.06) * 0.30 * exp(-length(p.xz - torch(i).xz) * 0.75);
        return c;
    }
    c = mix(c, chalk, max(max(three, lane), rest) * 0.92 * (K == 1 ? 1.0 : wear));
    for (int i = 0; i < 5; i++) {
        vec2 q = i == 0   ? vec2(-6.75, 0.2)
                 : i == 1 ? vec2(-5.5538, 4.6602)
                 : i == 2 ? vec2(0, 7.25)
                 : i == 3 ? vec2(5.5538, 4.6602)
                          : vec2(6.75, 0.2);
        float e = length(p.xz - q);
        if (e > 0.7)
            continue;
        c = mix(c, vec3(0.75, 0.78, 0.9), smoothstep(0.50 + f, 0.50 - f, e) * 0.10 + stroke(e - 0.52, 0.03, f) * 0.75);
    }
    c *= AMB * 1.4 + KEY * 0.96 * lamps * s;
    if (K == 1)
        shine = 0.42 * smoothstep(-6.4, -6.0, p.z);
    else
        c += BACK * 0.05 * pow(1.0 - abs(d.y), 6.0);
    return c;
}

// ---- around it
void fence(vec3 o, vec3 d, float t, inout vec3 c, float px) {
    for (int k = 0; k < 4; k++) {
        float s = k == 0 ? (-6.0 - o.z) / d.z : k == 3 ? (19.0 - o.z) / d.z : ((k == 1 ? -18.0 : 18.0) - o.x) / d.x;
        if (s < 0.0 || s > t)
            continue;
        vec3 p = o + d * s;
        bool along = k == 0 || k == 3;
        float u = along ? p.x : p.z;
        if (p.y < 0.0 || p.y > 4.8 || (along ? abs(p.x) > 18.0 : p.z < -6.0 || p.z > 19.0))
            continue;
        float f = px * s;
        if (p.y < 0.55) {
            shine = 0.0;
            vec3 w = mix(vec3(0.035, 0.024, 0.055), vec3(0.060, 0.022, 0.065), p.y) *
                     (0.9 + 0.2 * noise(vec2(u, p.y) * 8.0));
            float paint = smoothstep(0.35, 0.6, noise(vec2(u * 0.5, 3.0 + float(k))));
            if (K == 0)
                w = mix(w,
                        mix(vec3(0.16, 0.02, 0.12), vec3(0.02, 0.09, 0.14), noise(vec2(u * 0.23, 8.0))) *
                            (0.6 + 0.8 * noise(vec2(u * 3.0, p.y * 9.0))),
                        paint * 0.7);
            else
                w *= 0.4;
            c = w;
            continue;
        }
        if (p.y < 4.2) {
            float a = abs(fract((u + p.y) * 4.5) - 0.5) / 4.5, b = abs(fract((u - p.y) * 4.5) - 0.5) / 4.5;
            c = mix(c, K == 3 ? vec3(0.055, 0.035, 0.105) : vec3(0.085, 0.062, 0.13),
                    max(stroke(a, 0.006, f), stroke(b, 0.006, f)) * 0.9);
        }
        c = mix(c, K == 3 ? vec3(0.020, 0.014, 0.040) : vec3(0.055, 0.042, 0.085),
                max(stroke(fract(u / 3.5 + 0.5) * 3.5 - 1.75, 0.045, f) * step(p.y, 4.22), stroke(p.y - 4.2, 0.04, f)));
        if (K == 3) {
            vec3 g = along ? vec3(1.0, 0.07, 0.52) : vec3(0.04, 0.72, 1.0);
            float e = abs(p.y - 4.34);
            c += g * (stroke(e, 0.035, f) * 2.8 + 0.26 * exp(-e * 6.0) + 0.05 * exp(-e * 1.6));
        }
    }
}

// four banks of people, and a band of light in front of each
void stands(vec3 o, vec3 d, inout float t, inout vec3 c, float px) {
    for (int k = 0; k < 4; k++) {
        float at = k == 0 ? 6.2 : k == 3 ? 19.5 : 16.0;
        vec3 O = k == 0   ? vec3(o.x, o.y, -o.z)
                 : k == 3 ? vec3(o.x, o.y, o.z)
                 : k == 1 ? vec3(o.z, o.y, -o.x)
                          : vec3(o.z, o.y, o.x),
             D = k == 0   ? vec3(d.x, d.y, -d.z)
                 : k == 3 ? d
                 : k == 1 ? vec3(d.z, d.y, -d.x)
                          : vec3(d.z, d.y, d.x);
        float mid = k == 1 || k == 2 ? 6.65 : 0.0, wide = k == 1 || k == 2 ? 12.85 : 16.0;
        float s = (at - O.z) / D.z;
        if (D.z > 0.0 && s > 0.0 && s < t) {
            vec3 p = O + D * s;
            if (p.y > 0.0 && p.y < 1.15 && abs(p.x - mid) < wide) {
                t = s;
                shine = 0.0;
                float f = px * s, y = p.y / 1.15;
                vec3 led = mix(vec3(0.02, 0.20, 1.0), vec3(1.0, 0.10, 0.35), 0.5 + 0.5 * sin(p.x * 0.42 + float(k)));
                float v = abs(fract(p.x * 0.55 + abs(y - 0.5) * 0.9) - 0.5),
                      dots = 0.72 +
                             0.28 * smoothstep(0.5, 0.2, length(fract(p.xy * 22.0) - 0.5)) * smoothstep(0.04, 0.01, f);
                c = led * (0.24 + 1.15 * smoothstep(0.17, 0.12, v)) * dots * smoothstep(0.0, 0.06, y) *
                    smoothstep(1.0, 0.94, y);
                continue;
            }
        }
        const float up = 0.62;
        float q = D.y - up * D.z;
        s = (1.15 + up * (O.z - at) - O.y) / q;
        if (s < 0.0 || s > t)
            continue;
        vec3 p = O + D * s;
        float deep = p.z - at;
        if (deep < 0.0 || deep > 17.0 || abs(p.x - mid) > wide + deep)
            continue;
        t = s;
        shine = 0.0;
        float v = deep / 0.92, row = floor(v), b = fract(v), f = px * s * 1.3, lamp = 0.21 * exp(-deep * 0.10) + 0.028,
              aisle = abs(fract(p.x / 7.6 + 0.5) - 0.5) * 7.6;
        c = vec3(0.020, 0.022, 0.040) * (0.5 + b) * lamp * 3.0;
        if (aisle < 0.55)
            c += vec3(0.09, 0.08, 0.06) * smoothstep(0.75, 0.95, b) * lamp * 2.0;
        for (int j = 1; j >= -1; j--) {  // whoever may be in the way here, the farthest first
            float r = row + float(j), u = (at + r * 0.92 + 0.45 - O.z) / D.z;
            if (r < 0.0 || r > 17.0)
                continue;
            vec3 q = O + D * u;
            if (abs(fract(q.x / 7.6 + 0.5) - 0.5) * 7.6 < 0.7 || abs(q.x - mid) > wide + r * 0.9)
                continue;
            float cell = q.x / 0.60 + 0.5 * mod(r, 2.0), id = floor(cell), h = hash(vec2(id, r + float(k) * 50.0));
            if (h < 0.06)
                continue;
            vec2 z = vec2((fract(cell) - 0.5) * 0.60 + (h - 0.5) * 0.08,
                          q.y - 1.15 - up * r * 0.92 - 0.10 + (h - 0.5) * 0.07);
            if (z.y > 1.15 || z.y < -0.1)
                continue;
            float up_ = step(h, 0.17), head = length((z - vec2(0, 0.74)) * vec2(1.12, 1.0)) - 0.115,
                  body =
                      length(max(abs(z - vec2(0, 0.28)) - vec2(0.12 - 0.04 * smoothstep(0.3, 0.6, z.y), 0.24), 0.0)) -
                      0.08,
                  arms =
                      up_ > 0.5
                          ? length(vec2(abs(z.x) - 0.20 - 0.10 * (z.y - 0.5), max(abs(z.y - 0.74) - 0.22, 0.0))) - 0.034
                          : 1.0;
            body = min(body, length(vec2(max(abs(z.x) - 0.115, 0.0), z.y - 0.49)) - 0.075);
            float hh = hash(vec2(id * 1.7, r * 3.1)), x = abs(z.x);
            vec3 shirt = hh < 0.24   ? vec3(0.58, 0.10, 0.07)
                         : hh < 0.46 ? vec3(0.07, 0.15, 0.46)
                         : hh < 0.62 ? vec3(0.56, 0.55, 0.53)
                         : hh < 0.74 ? vec3(0.58, 0.37, 0.07)
                         : hh < 0.88 ? vec3(0.09, 0.09, 0.12)
                                     : vec3(0.08, 0.30, 0.22),
                 skin = mix(vec3(0.13, 0.055, 0.030), vec3(0.66, 0.38, 0.25), hash(vec2(id, r * 5.0)));
            float light = lamp * (0.35 + 1.0 * smoothstep(0.0, 0.75, z.y)) * (0.8 + 0.4 * h);
            // the arms hang down unless they are up; the hands lie in the lap
            float round_ = 1.0 - 0.45 * smoothstep(0.02, 0.20, x), seam = (1.0 - up_) * smoothstep(0.46, 0.38, z.y),
                  hands = up_ > 0.5 ? 1.0 : length((vec2(x, z.y) - vec2(0.050, 0.06)) * vec2(0.8, 1.0)) - 0.036,
                  neck = max(x - 0.040, abs(z.y - 0.60) - 0.05);
            c = mix(c, shirt * light * round_ * (1.0 - 0.45 * seam * stroke(x - 0.118, 0.010, f)),
                    smoothstep(f, -f, body));
            c = mix(c, skin * light * 0.75, smoothstep(f, -f, min(neck, hands)));
            c = mix(c, skin * light * 1.15 * (1.0 - 0.25 * smoothstep(0.03, 0.11, x)),
                    smoothstep(f, -f, min(head, arms)));
            c = mix(c, vec3(0.02) * light,
                    0.8 * smoothstep(0.012, 0.004, f) *
                        smoothstep(f, -f, length(vec2(x - 0.040, z.y - 0.735)) - 0.012));
            c = mix(c, mix(vec3(0.03, 0.02, 0.02), vec3(0.24, 0.13, 0.05), step(0.8, hh)) * light,
                    smoothstep(f, -f, max(head, 0.77 - z.y + 0.05 * h)));
        }
    }
}

void palms(vec3 o, vec3 d, float t, inout vec3 c, float px) {
    for (int i = 0; i < 8; i++) {
        vec4 a = i == 0   ? vec4(-9.4, -8.6, 7.2, 0.9)
                 : i == 1 ? vec4(9.8, -9.8, 8.4, -1.1)
                 : i == 2 ? vec4(-4.6, -13.5, 6.4, -0.7)
                 : i == 3 ? vec4(13.6, -2.0, 7.4, -0.9)
                 : i == 4 ? vec4(-13.8, -1.6, 8.0, 1.0)
                 : i == 5 ? vec4(12.6, 9.0, 6.8, 0.8)
                 : i == 6 ? vec4(-12.9, 10.4, 7.0, -0.8)
                          : vec4(5.2, -15.5, 7.6, 0.8);
        vec2 to = a.xy - o.xz, l = normalize(to);
        float s = dot(to, l) / dot(d.xz, l);
        if (s < 0.0 || s > t)
            continue;
        vec3 p = o + d * s;
        vec2 z = vec2(dot(p.xz - a.xy, vec2(-l.y, l.x)), p.y);
        if (abs(z.x) > 4.2 || z.y > a.z + 2.4 || z.y < 0.0)
            continue;
        float f = px * s;
        vec2 top = vec2(a.w, a.z);
        float y = z.y / a.z, bow = a.w * y * y;
        float ring = 0.85 + 0.3 * step(0.5, fract(z.y * 4.0));
        if (y < 1.0)
            c = mix(c,
                    mix(vec3(0.20, 0.115, 0.065), vec3(0.52, 0.32, 0.17),
                        smoothstep(0.10, -0.12, (z.x - bow) * sign(dot(vec2(-l.y, l.x), SUN.xz)) * -1.0)) *
                        ring,
                    smoothstep(f, -f, abs(z.x - bow) - mix(0.17, 0.10, y)));
        // leaves: each hangs in a bow, split along its sides
        vec2 q = z - top;
        for (int j = 0; j < 11; j++) {
            float g = float(j), h = hash(vec2(g, float(i) + 3.0)), e = 3.14159 * (g + 0.5 * h) / 10.0,
                  reach = 2.1 + 1.3 * h, side = cos(e), u = q.x / (side * reach + (side < 0.0 ? -0.06 : 0.06));
            if (u < 0.0 || u > 1.0)
                continue;
            float mid = sin(e) * reach * (0.62 * u) - (1.25 + 0.5 * h) * u * u,
                  w = 0.34 * sin(3.14159 * pow(u, 0.6)) * (0.72 + 0.28 * abs(sin(u * 46.0))), off = q.y - mid;
            float in_ = smoothstep(f, -f, abs(off + w * 0.55) - w);
            c = mix(c,
                    mix(vec3(0.030, 0.085, 0.030), vec3(0.20, 0.30, 0.070),
                        clamp(0.5 + off / w * 0.6 + 0.35 * h, 0.0, 1.0)),
                    in_);
        }
    }
}

void masts(vec3 o, vec3 d, inout float t, inout vec3 c) {
    vec3 n;
    for (int i = 0; i < 2; i++) {
        float x = i == 0 ? -10.5 : 10.5;
        if (box(o, d, vec3(x - 0.07, 0, -7.1), vec3(x + 0.07, 8.2, -6.96), t, n))
            c = vec3(0.030, 0.022, 0.05);
        if (box(o, d, vec3(x - 1.0, 8.1, -7.15), vec3(x + 1.0, 8.9, -7.0), t, n)) {
            vec3 p = o + d * t;
            vec2 g = abs(fract(vec2((p.x - x + 1.0) * 2.0, (p.y - 8.1) * 2.5)) - 0.5);
            c = n.z > 0.5
                    ? (K == 3 ? vec3(1.6, 1.9, 2.6) : vec3(2.4, 2.0, 1.5)) * smoothstep(0.46, 0.36, max(g.x, g.y)) +
                          0.05
                    : vec3(0.03);
        }
    }
}

// a rack at every spot, beside where the shooter stands: two rails on legs. Its balls are play.frag's
void stands_(vec3 o, vec3 d, inout float t, inout vec3 c) {
    for (int i = 0; i < 5; i++) {
        vec2 q = i == 0   ? vec2(-6.75, 0.2)
                 : i == 1 ? vec2(-5.5538, 4.6602)
                 : i == 2 ? vec2(0, 7.25)
                 : i == 3 ? vec2(5.5538, 4.6602)
                          : vec2(6.75, 0.2),
             out_ = normalize(q), side = vec2(out_.y, -out_.x), m = q - side * 1.22 - out_ * 0.5;
        vec3 r = vec3(o.x - m.x, o.y, o.z - m.y), O = vec3(dot(r.xz, side), r.y, dot(r.xz, out_)),
             D = vec3(dot(d.xz, side), d.y, dot(d.xz, out_)), n;
        bool hit = false;
        float u = t;
        if (!box(O, D, vec3(-0.62, 0, -0.2), vec3(0.62, 0.9, 0.2), u, n) &&
            !(abs(O.x) < 0.6 && abs(O.z) < 0.2 && O.y < 0.9))
            continue;
        vec3 k = K == 4   ? vec3(0.10, 0.075, 0.070)
                 : K == 3 ? vec3(0.05, 0.05, 0.08)
                 : K == 2 ? vec3(0.75, 0.74, 0.70)
                          : vec3(0.22, 0.22, 0.27),
             nn;
        for (int j = 0; j < 2; j++) {
            float z = j == 0 ? -0.10 : 0.10, x = j == 0 ? -0.57 : 0.57;
            if (box(O, D, vec3(-0.60, 0.68, z - 0.018), vec3(0.60, 0.715, z + 0.018), t, n)) {
                hit = true;
                nn = n;
            }
            for (int l = 0; l < 2; l++) {
                float zl = l == 0 ? -0.10 : 0.10;
                if (box(O, D, vec3(x - 0.018, 0.0, zl - 0.018), vec3(x + 0.018, 0.70, zl + 0.018), t, n)) {
                    hit = true;
                    nn = n;
                }
            }
            if (box(O, D, vec3(x - 0.015, 0.20, -0.10), vec3(x + 0.015, 0.24, 0.10), t, n)) {
                hit = true;
                nn = n;
            }
        }
        if (box(O, D, vec3(-0.57, 0.20, -0.02), vec3(0.57, 0.24, 0.02), t, n)) {
            hit = true;
            nn = n;
        }
        if (hit) {
            shine = 0.0;
            vec3 w = vec3(side.x * nn.x + out_.x * nn.z, nn.y, side.y * nn.x + out_.y * nn.z);
            c = lit(k, w, d, 0.2);
        }
    }
}

// a tree, at Christmas; its lights are play.frag's
void tree(vec3 o, vec3 d, float t, inout vec3 c, float px) {
    vec2 a = vec2(-8.6, -4.3), to = a - o.xz, l = normalize(to);
    float s = dot(to, l) / dot(d.xz, l);
    if (s < 0.0 || s > t)
        return;
    vec3 p = o + d * s;
    vec2 z = vec2(dot(p.xz - a, vec2(-l.y, l.x)), p.y);
    if (abs(z.x) > 1.8 || z.y > 5.0 || z.y < 0.0)
        return;
    float f = px * s;
    if (z.y < 0.6)
        c = mix(c, vec3(0.10, 0.05, 0.03), smoothstep(f, -f, abs(z.x) - 0.10));
    if (z.y > 0.45) {
        float y = (z.y - 0.45) / 4.05, tier = fract(y * 5.0),
              w = 1.45 * (1.0 - y) * (0.72 + 0.34 * (1.0 - tier)) + 0.035 * sin(z.x * 47.0) * (1.0 - tier);
        vec2 e = vec2(z.x * 30.0, z.y * 9.0 + abs(z.x) * 7.0);
        float n = noise(e) * 0.6 + noise(e * 2.3 + 5.0) * 0.4;
        vec3 g = mix(vec3(0.010, 0.045, 0.028), vec3(0.035, 0.150, 0.065), n * (0.4 + 0.6 * tier)) *
                 (1.25 - 0.6 * abs(z.x) / max(w, 0.1));
        g = mix(g, vec3(0.62, 0.68, 0.80), smoothstep(0.25, 0.75, n + 0.25 - tier * 1.6) * 0.65);
        if (y < 1.0) {
            float in_ = smoothstep(f, -f, abs(z.x) - w);
            c = mix(c, g * 1.6, in_);
            shine *= 1.0 - in_;
        }
    }
}

// hewn posts with a bowl; the fire in them is play.frag's
void torches(vec3 o, vec3 d, inout float t, inout vec3 c) {
    vec3 n;
    for (int i = 0; i < 4; i++) {
        vec3 q = torch(i);
        for (int k = 0; k < 3; k++) {
            float w = k == 0   ? 0.30
                      : k == 1 ? 0.19
                               : 0.34,
                  y0 = k == 0   ? 0.0
                       : k == 1 ? 0.22
                                : q.y - 0.20,
                  y1 = k == 0   ? 0.22
                       : k == 1 ? q.y - 0.20
                                : q.y;
            if (!box(o, d, vec3(q.x - w, y0, q.z - w), vec3(q.x + w, y1, q.z + w), t, n))
                continue;
            vec3 p = o + d * t;
            float u = abs(n.x) > 0.5 ? p.z - q.z : p.x - q.x,
                  g = noise(vec2(u * 9.0 + float(i) * 5.0, p.y * 7.0)) * 0.6 + noise(vec2(u * 23.0, p.y * 19.0)) * 0.4;
            shine = 0.0;
            c = lit(vec3(0.075, 0.058, 0.056) * (0.55 + 0.9 * g), n, d, 0.05) +
                vec3(0.50, 0.12, 0.015) * smoothstep(0.7, 1.6, p.y) * 0.55;
            if (k == 1)
                c += vec3(1.4, 0.34, 0.04) * smoothstep(0.030, 0.010, abs(g - 0.52)) * 0.8;
            if (k == 2 && n.y > 0.5)
                c = vec3(1.6, 0.55, 0.10);
        }
    }
}

vec3 all(vec3 o, vec3 d, float px, out float t) {
    vec3 c, n;
    t = FAR;
    shine = 0.0;
    float far = K == 2 || K == 4 ? 400.0 : 60.0;
    if (d.y < -0.0005 && !MIRROR) {
        float s = -o.y / d.y;
        if (s < far) {
            t = s;
            c = ground(o + d * s, s, d, px);
            if (K == 4)
                c = mix(c, vec3(0.105, 0.016, 0.007), smoothstep(30.0, 190.0, s));
            else if (K != 1)
                c = mix(c, K == 2 ? sky(vec3(d.x, -0.0005, d.z), px) : FOG,
                        K == 2 ? smoothstep(40.0, 300.0, s) * 0.55 : smoothstep(14.0, 50.0, s));
        } else
            c = K == 2 ? sky(vec3(d.x, -0.0005, d.z), px) * 0.85 : FOG;
    } else
        c = sky(d, px);
    if (K == 0 || K == 3)
        masts(o, d, t, c);
    if (K == 1) {
        stands(o, d, t, c, px);
    }
    if (K == 4)
        torches(o, d, t, c);
    float w = post(o, d, t, n);
    if (w > 0.0) {
        shine = 0.0;
        c = lit(w > 1.5 ? (K == 1   ? vec3(0.045, 0.05, 0.07)
                           : K == 4 ? vec3(0.050, 0.040, 0.040)
                           : K == 2 ? vec3(0.62, 0.62, 0.60)
                                    : vec3(0.10, 0.10, 0.14))
                        : (K == 1   ? vec3(0.02, 0.05, 0.30)
                           : K == 4 ? vec3(0.32, 0.030, 0.008)
                           : K == 2 ? vec3(0.90, 0.22, 0.10)
                           : K == 3 ? vec3(0.05, 0.05, 0.07)
                                    : vec3(0.42, 0.04, 0.16)),
                n, d, 0.15);
    }
    if (!MIRROR && racks > 0.5)
        stands_(o, d, t, c);
    if (K == 0 || K == 3)
        fence(o, d, t, c, px);
    if (cam[3].w > 0.5 && K != 2 && K != 4 && !MIRROR)
        tree(o, d, t, c, px);
    if (K == 2)
        palms(o, d, t, c, px);
    if (K == 0 || K == 3)
        for (int i = 0; i < 2; i++) {
            vec3 l = vec3(i == 0 ? -10.5 : 10.5, 8.5, -7.0) - o;
            float b = dot(l, d), e = length(l - d * b);
            if (b > 0.0 && b < t + 40.0)
                c += (K == 3 ? vec3(0.55, 0.70, 1.0) * 0.7 : vec3(1.0, 0.86, 0.66)) *
                     (0.42 * exp(-e * 1.3) + 0.06 * exp(-e * 0.3));
        }
    return c;
}

vec3 look(vec2 uv, float px, vec2 seed) {
    vec3 o = cam[0].xyz, d = normalize(cam[3].xyz + (cam[1].xyz * uv.x + cam[2].xyz * uv.y / cam[1].w) * cam[0].w);
    float t, t2;
    vec3 c = all(o, d, px, t);
    float back = shine;
    if (back > 0.001) {  // the ground gives back what stands around it: wet, or polished
        vec3 p = o + d * t;
        float grit = K == 3 ? 0.050 : 0.010, blur = K == 3 ? 0.035 : 0.012;
        vec2 j =
            (vec2(noise(p.xz * 6.0) + noise(p.xz * 17.0), noise(p.zx * 7.0 + 9.0) + noise(p.zx * 19.0)) - 1.0) * grit;
        if (rays > 1.5)
            j += (vec2(hash(seed), hash(seed + 7.7)) - 0.5) * blur;
        MIRROR = true;
        vec3 r = normalize(vec3(d.x + j.x, -d.y + abs(j.y) * 1.4, d.z + j.y)),
             e = all(p + vec3(0, 0.001, 0), r, px * 3.0, t2);
        MIRROR = false;
        c += min(e, vec3(K == 1 ? 0.9 : 1.6)) * back * (0.10 + 0.90 * pow(1.0 - max(0.0, -d.y), 3.5));
    }
    return c;
}

void main() {
    setup();
    vec2 uv = vec2(qt_TexCoord0.x * 2.0 - 1.0, 1.0 - qt_TexCoord0.y * 2.0), pix = vec2(dFdx(uv.x), dFdy(uv.y));
    float px = abs(pix.x) * cam[0].w;
    int n = int(rays + 0.5);
    vec3 c = vec3(0);
    // each ray in the colours of the screen: bright edges stay smooth
    for (int i = 0; i < n; i++) {
        vec2 j = n == 1 ? vec2(0) : fract(vec2(0.7548777, 0.5698403) * (first + float(i)) + 0.5) - 0.5;
        c += tone(look(uv + j * pix, n == 1 ? px : px * 0.7, gl_FragCoord.xy + 13.7 * (first + float(i))), uv);
    }
    c = c / float(n) + (hash(gl_FragCoord.xy) - 0.5) / 255.0;
    fragColor = vec4(c, 1.0) * qt_Opacity;
}
