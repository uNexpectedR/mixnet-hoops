// Shared by scene.frag (the place, painted when the camera moves) and play.frag (what moves in it, painted every frame
// over it). Metres, as in core/src/hoop.h: the ring's middle over x 0, z 0. Each has `court` and `cam` among its
// uniforms: cam is [eye, tan(fov/2)] [right, aspect] [up, time] [forward, 1 at Christmas]. Courts: 0 street, 1 arena, 2
// beach, 3 neon, 4 inferno.
const float FAR = 1e4, RINGY = 3.05, RING = 0.31, BALL = 0.165;
vec3 SUN, KEY, AMB, BACK, FOG;
int K;

void setup() {
    K = int(court + 0.5);
    if (K == 1) {
        SUN = vec3(-0.170, 0.955, 0.243);
        KEY = vec3(1.60, 1.50, 1.36);
        AMB = vec3(0.30, 0.31, 0.40);
        BACK = vec3(0.45, 0.60, 1.0);
        FOG = vec3(0.010, 0.012, 0.026);
    } else if (K == 2) {
        SUN = vec3(-0.690, 0.590, 0.419);
        KEY = vec3(1.75, 1.30, 0.84);
        AMB = vec3(0.28, 0.36, 0.54);
        BACK = vec3(1.0, 0.62, 0.34);
        FOG = vec3(0.62, 0.55, 0.55);
    } else if (K == 3) {
        SUN = vec3(-0.302, 0.905, 0.300);
        KEY = vec3(0.62, 0.72, 1.05);
        AMB = vec3(0.26, 0.20, 0.44);
        BACK = vec3(1.0, 0.12, 0.70);
        FOG = vec3(0.022, 0.012, 0.050);
    } else if (K == 4) {
        SUN = vec3(-0.330, 0.860, 0.389);
        KEY = vec3(1.34, 1.02, 0.80);
        AMB = vec3(0.34, 0.20, 0.19);
        BACK = vec3(1.0, 0.30, 0.06);
        FOG = vec3(0.150, 0.026, 0.010);
    } else {
        SUN = vec3(-0.360, 0.830, 0.426);
        KEY = vec3(1.30, 1.18, 1.02);
        AMB = vec3(0.30, 0.24, 0.42);
        BACK = vec3(1.0, 0.45, 0.22);
        FOG = vec3(0.085, 0.030, 0.075);
    }
}

vec3 hue(float c) {
    int i = int(c + 0.5);
    return i == 0   ? vec3(1.0, 0.16, 0.08)
           : i == 1 ? vec3(0.05, 0.42, 1.0)
           : i == 2 ? vec3(0.16, 0.82, 0.12)
           : i == 3 ? vec3(1.0, 0.62, 0.03)
                    : vec3(0.95, 0.30, 0.05);
}

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

// a line w to each side, f a pixel's size there
float stroke(float d, float w, float f) {
    float k = max(w, f * 0.5);
    return (1.0 - smoothstep(k - f * 0.6, k + f * 0.6, abs(d))) * w / k;
}

bool box(vec3 o, vec3 d, vec3 a, vec3 b, inout float t, out vec3 n) {
    vec3 i = 1.0 / d, u = (a - o) * i, v = (b - o) * i, m = min(u, v), x = max(u, v);
    float s = max(max(m.x, m.y), m.z), e = min(min(x.x, x.y), x.z);
    if (s > e || s < 0.0 || s > t)
        return false;
    t = s;
    n = -sign(d) * step(m.yzx, m.xyz) * step(m.zxy, m.xyz);
    return true;
}

vec3 lit(vec3 c, vec3 n, vec3 d, float gloss) {
    float k = max(0.0, dot(n, SUN)), s = 0.5 + 0.5 * n.y, edge = pow(max(0.0, 1.0 + dot(n, d)), 3.0);
    vec3 rim = BACK * edge * 0.55;
    if (K == 3)
        rim = (vec3(1.0, 0.10, 0.62) * max(0.0, 0.25 - n.x) + vec3(0.05, 0.75, 1.0) * max(0.0, 0.25 + n.x)) *
              (0.18 + edge * 1.1);
    if (K == 1)
        rim *= 0.6;
    if (K == 4)
        rim += vec3(1.0, 0.24, 0.03) * (0.30 * max(0.0, 0.35 - n.y) + 0.35 * max(0.0, -n.z) * edge) +
               c * vec3(0.95, 0.52, 0.34) * max(0.0, 0.15 - n.z) * 0.85;
    return c * (AMB * (0.45 + 0.75 * s) + KEY * k) + rim * (0.15 + 0.6 * c) +
           gloss * pow(max(0.0, dot(reflect(d, n), SUN)), 28.0);
}

// inferno: a slab of black rock in a lake of lava, four fires, and the mountain behind it (where on the sky its mouth
// is)
const vec2 PEAK = vec2(-0.215, 0.105);

float slab(vec3 p) {
    return max(abs(p.x) - 9.6, max(-4.6 - p.z, p.z - 16.4)) + 0.9 * (noise(p.xz * 0.9) - 0.5) +
           0.25 * (noise(p.xz * 3.7) - 0.5);
}

vec3 torch(int i) {
    return i == 0   ? vec3(-7.4, 1.55, -3.7)
           : i == 1 ? vec3(7.4, 1.55, -3.7)
           : i == 2 ? vec3(-3.9, 1.55, -4.2)
                    : vec3(3.9, 1.55, -4.2);
}

// the stand's post and arm: in the picture of the place, and in front of what flies behind them
float post(vec3 o, vec3 d, inout float t, out vec3 n) {
    float w = 0.0;
    vec3 m;
    n = vec3(0, 1, 0);
    if (box(o, d, vec3(-0.10, 0, -3.05), vec3(0.10, 3.75, -2.80), t, m)) {
        n = m;
        w = o.y + d.y * t < 1.9 ? 1.0 : 2.0;
    }
    if (box(o, d, vec3(-0.07, 3.42, -2.95), vec3(0.07, 3.56, -0.52), t, m)) {
        n = m;
        w = 2.0;
    }
    if (box(o, d, vec3(-0.45, 3.30, -0.58), vec3(0.45, 3.36, -0.50), t, m)) {
        n = m;
        w = 2.0;
    }
    if (box(o, d, vec3(-0.45, 3.70, -0.58), vec3(0.45, 3.76, -0.50), t, m)) {
        n = m;
        w = 2.0;
    }
    return w;
}

vec3 tone(vec3 c, vec2 uv) {
    c *= 0.86;
    c = c * (2.51 * c + 0.03) / (c * (2.43 * c + 0.59) + 0.14);
    c = pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
    return c * (1.0 - 0.14 * dot(uv * 0.75, uv * 0.75));
}
