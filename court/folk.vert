#version 440
#extension GL_GOOGLE_include_directive : enable
// The four people: bodies made of rings (ui/qml/bodies.png, from court/bodies), bent to the joints of ui/qml/Joints.js.
layout(location = 0) in vec4 qt_Vertex;
layout(location = 1) in vec2 qt_MultiTexCoord0;
layout(location = 0) out vec3 rest;  // where this is on them when they only stand
layout(location = 1) out vec3 wn;
layout(location = 2) out vec3 wp;
layout(location = 3) out vec3 how;  // where in the picture of them, how high up
layout(location = 4) out float mat_;
#include "folk.glsl"
layout(binding = 1) uniform sampler2D bodies;
layout(binding = 7) uniform sampler2D player;  // a model (court/bodies/photo): rows of 512 points, then their order

const float N = 81.0;
const vec3 LO = vec3(-0.9, -0.05, -0.4);

struct Bone {
    vec3 o;
    mat3 m;
    float l, t;
};  // a place, three directions, the second along it, how long it is, and how far its end is turned round itself

#define J(m) m[int(who)].xyz

mat3 lie(vec3 x, vec3 y) {
    y = normalize(y);
    x = normalize(x - y * dot(x, y));
    return mat3(x, y, cross(x, y));
}

mat3 along(vec3 y, vec3 h) {
    y = normalize(y);
    vec3 x = normalize(cross(y, h));
    return mat3(x, y, cross(x, y));
}

// which way the palms look on the bodies as they stand
vec3 palm(float s) { return model > 0.5 ? vec3(-s, -0.15, -0.25) : vec3(-0.75 * s, -0.665, -0.01); }

mat3 half_(mat3 a, mat3 b, float k) { return lie(mix(a[0], b[0], k), mix(a[1], b[1], k)); }

// the shortest turn that brings one direction to another
mat3 turn(vec3 a, vec3 b) {
    vec3 v = cross(a, b);
    mat3 k = mat3(0, v.z, -v.y, -v.z, 0, v.x, v.y, -v.x, 0);
    return mat3(1.0) + k + k * k / max(1.0 + dot(a, b), 1e-3);
}

struct Limb {
    vec3 a, b, c, d;
};

Limb armOf(bool now, bool r) {
    float s = r ? 1.0 : -1.0;
    if (now)
        return r ? Limb(J(jSR), J(jER), J(jAR), J(jDR)) : Limb(J(jSL), J(jEL), J(jAL), J(jDL));
    if (model > 0.5)  // it stands with its arms down
        return Limb(vec3((0.196 - 0.014 * female) * s, 1.472, -0.018), vec3((0.240 - 0.014 * female) * s, 1.165, -0.030), vec3((0.263 - 0.014 * female) * s, 0.905, 0.062),
                    normalize(vec3(-0.13 * s, -0.95, 0.23)));
    vec3 a = vec3((0.212 - 0.014 * female) * s, 1.48, 0), b = a + normalize(vec3(0.66 * s, -0.745, -0.012)) * 0.30,
         c = b + normalize(vec3(0.505 * s, -0.475, 0.705)) * 0.30;
    return Limb(a, b, c, normalize(vec3(0.43 * s, -0.49, 0.755)));
}

Limb legOf(bool now, bool r) {
    float s = r ? 1.0 : -1.0;
    if (now)
        return r ? Limb(J(jHR), J(jKR), J(jFR), vec3(jFL[int(who)].w, jFR[int(who)].w, 0))
                 : Limb(J(jHL), J(jKL), J(jFL), vec3(jKL[int(who)].w, jKR[int(who)].w, 0));
    if (model > 0.5)
        return Limb(vec3(0.100 * s, 0.980, 0), vec3(0.118 * s, 0.516, 0.010), vec3(0.146 * s, 0.085, -0.048),
                    vec3(1, 0, 0));
    vec3 a = vec3(0.10 * s, 0.98, 0), b = a + normalize(vec3(0.075 * s, -0.997, 0.080)) * 0.465,
         c = b + normalize(vec3(0.110 * s, -0.993, -0.03)) * 0.43;
    return Limb(a, b, c, vec3(1, 0, 0));
}

Bone boneOf(int i, bool now) {
    vec3 pel = now ? J(jPel) : vec3(0, 0.98, 0), che = now ? J(jChe) : vec3(0, 1.41, 0),
         hea = now ? J(jHea) : vec3(0, 1.715, 0.03), up = che - pel;
    if (i == 0)
        return Bone(pel, lie(now ? J(jHR) - J(jHL) : vec3(1, 0, 0), up), length(up), 0.0);
    mat3 chest = lie(now ? J(jSR) - J(jSL) : vec3(1, 0, 0), up), top = mat3(1.0);
    if (i == 1)
        return Bone(che, chest, 1.0, 0.0);
    if (now) {
        float cy = jChe[int(who)].w, sy = jHea[int(who)].w, cp = jHL[int(who)].w, sp = jHR[int(who)].w;
        top = mat3(cy, 0, -sy, -sy * sp, cp, -cy * sp, sy * cp, sp, cy * cp);
    }
    if (i == 2)
        return Bone(che, lie(chest[0] + top[0], hea - che), length(hea - che), 0.0);
    if (i == 3)
        return Bone(hea, top, 1.0, 0.0);
    bool r = (i & 1) == 1;
    float s = r ? 1.0 : -1.0;
    if (i < 14) {
        Limb q = armOf(now, r);
        vec3 h = q.b - (q.a + q.c) * 0.5;
        mat3 u = along(q.b - q.a, h);
        if (now && i < 8 && model > 0.5) {
            // Half the way of the arm goes to the shoulder, round by the side and the front and never through the body.
            // Both parts take the shortest turn; what the elbow turns the arm round itself comes in along the arm
            Limb z = armOf(false, r);
            vec3 y0 = chest * normalize(z.b - z.a), y1 = u[1];
            vec3 way = normalize(y0 + y1 + chest * vec3(0.75 * s, 0, 0.55) * smoothstep(-0.2, 0.9, -dot(y0, y1)));
            mat3 h_ = turn(y0, way) * chest * along(z.b - z.a, z.b - (z.a + z.c) * 0.5);
            if (i < 6)
                return Bone(q.a, h_, 1.0, 0.0);
            h_ = turn(way, y1) * h_;
            return Bone(q.a, h_, length(q.b - q.a), atan(dot(u[0], h_[2]), dot(u[0], h_[0])));
        }
        if (i > 5 && i < 8)
            return Bone(q.a, u, length(q.b - q.a), 0.0);
        if (i < 6) {  // the shoulder goes half the way the arm does
            if (now) {
                Limb z = armOf(false, r);
                mat3 stay =
                    chest * transpose(lie(vec3(1, 0, 0), vec3(0, 1, 0))) * along(z.b - z.a, z.b - (z.a + z.c) * 0.5);
                u = half_(stay, u, 0.5);
            }
            return Bone(q.a, u, 1.0, 0.0);
        }
        mat3 f = along(q.c - q.b, h);
        float l = length(q.c - q.b);
        // palms look at each other, and ahead when the hands are up
        mat3 w = along(q.d, now ? mix(vec3(-s, -0.10, 0.10), vec3(-s, -0.10, 0.35), smoothstep(-0.1, 0.7, q.d.y))
                                : palm(s));
        if (i > 11)
            return Bone(q.c, w, 1.0, 0.0);
        float t = 0.0;
        if (now) {  // the forearm turns with them, more and more towards the wrist
            Limb z = armOf(false, r);
            mat3 f0 = along(z.c - z.b, z.b - (z.a + z.c) * 0.5), w0 = along(z.d, palm(s));
            vec3 x = (w * transpose(w0) * f0)[0];
            t = atan(dot(x, f[2]), dot(x, f[0]));
        }
        return Bone(q.b, f, l, t);
    }
    Limb q = legOf(now, r);
    vec3 k = q.b - (q.a + q.c) * 0.5;
    if (i < 16)
        return Bone(q.a, along(q.b - q.a, k), length(q.b - q.a), 0.0);
    if (i < 18)
        return Bone(q.b, along(q.c - q.b, k), length(q.c - q.b), 0.0);
    float c = q.d.x, sn = q.d.y;
    return Bone(q.c, mat3(1, 0, 0, 0, c, sn, 0, -sn, c), 1.0, 0.0);
}

// an athlete's arm: round about 34 cm at the upper arm for the men and 29 for the women, y from joint to joint
float muscle(int b, float y) {
    if (b == 6 || b == 7)
        return 1.0 + 0.17 * smoothstep(0.0, 0.40, y) * (1.0 - 0.55 * smoothstep(0.60, 1.0, y));
    if (b > 7 && b < 12)
        return 1.0 + mix(0.077, 0.05, smoothstep(0.0, 1.0, y));
    return b == 12 || b == 13 ? 1.05 : 1.0;
}

ivec3 texel(ivec2 at, int plane) {
    if (model > 0.5)
        return ivec3(texelFetch(player, at + ivec2(0, plane * int(model)), 0).rgb * 255.0 + 0.5);
    return ivec3(texelFetch(bodies, at + ivec2(0, plane * int(rows)), 0).rgb * 255.0 + 0.5);
}

void main() {
    ivec2 g = ivec2(qt_MultiTexCoord0 * vec2(N - 1.0, rows - 1.0) + 0.5);
    g.x += int(look) * int(N);
    if (model > 0.5) {  // which point is next
        int i = int(qt_MultiTexCoord0.y * (rows - 1.0) + 0.5) * 2 + int(1.5 - qt_MultiTexCoord0.x);  // (Qt cuts its cells the other way)
        ivec3 o = ivec3(texelFetch(player, ivec2(i % 512, 7 * int(model) + i / 512), 0).rgb * 255.0 + 0.5);
        i = o.r * 256 + o.g;
        g = ivec2(i % 512, i / 512);
    }
    ivec3 hi = texel(g, 0), lo = texel(g, 1), id = texel(g, 2), wt = texel(g, 3), nh = texel(g, 4), t = texel(g, 5),
          e = texel(g, 6);
    rest = LO + vec3(hi * 256 + lo) / 65535.0 * 2.1;
    vec3 n = vec3(nh * 256 + ivec3(e.yz, 128)) / 65535.0 * 2.0 - 1.0;
    how = vec3(vec2(t.x * 256 + t.y, t.z * 256 + e.x) / 65535.0 * 4.0 - 0.5, 0);
    mat_ = float(wt.z) / 10.0;
    vec3 w = vec3(wt.xy, 0) / 255.0, p = vec3(0), m = vec3(0);
    w.z = max(0.0, 1.0 - w.x - w.y);
    ivec3 bone = (id + 5) / 10;
    if (model > 0.5) {  // the elbow bends over a hand's width: how much of a point belongs to either side of it
        float arm = 0.0;
        int first = -1, r = 0;
        for (int i = 0; i < 3; i++)
            if (w[i] > 0.0 && bone[i] > 5 && bone[i] < 12) {
                arm += w[i];
                w[i] = 0.0;
                r = bone[i] & 1;
                first = first < 0 ? i : first;
            }
        if (arm > 0.0) {
            Limb z = armOf(false, r == 1);
            vec3 along_ = normalize(normalize(z.b - z.a) + normalize(z.c - z.b));
            float k = smoothstep(-0.075, 0.075, dot(rest - z.b, along_));
            // two of the three places are free, but where the arm meets both chest and shoulder: there k is 0
            int other = w[(first + 1) % 3] <= 0.0 ? (first + 1) % 3 : (first + 2) % 3;
            bool free = w[other] <= 0.0;
            bone[first] = 6 + r;
            w[first] = free ? arm * (1.0 - k) : arm;
            if (free) {
                bone[other] = 8 + r;
                w[other] = arm * k;
            }
        }
    }
    // an arm that goes up takes the collarbone along: the slope from the neck to the shoulder rises with the joint
    float raised = 0.0, side = sign(rest.x), pit = 0.0;
    vec3 rise = vec3(0), joint = vec3(0), arm = vec3(0, 1, 0);
    mat3 chest = mat3(1.0);
    if (model > 0.5 && rest.y > 1.10 && rest.y < 1.66) {
        Limb q = armOf(true, side > 0.0), z = armOf(false, side > 0.0);
        Bone c = boneOf(1, true);
        chest = c.m;
        joint = q.a;
        arm = normalize(q.b - q.a);
        raised = smoothstep(-0.2, 0.75, dot(arm, chest[1]));
        rise = (q.a - c.o - chest * (z.a - vec3(0, 1.41, 0))) * 1.3 * raised * smoothstep(0.02, 0.27, abs(rest.x))
               * smoothstep(1.39, 1.52, rest.y);
        float limb = 0.0, body = 0.0;
        for (int i = 0; i < 3; i++)
            if (bone[i] > 3 && bone[i] < 8)
                limb += w[i];
            else if (bone[i] < 4)
                body += w[i];
        pit = 4.0 * limb * body * raised * smoothstep(1.43, 1.33, rest.y) * smoothstep(1.12, 1.20, rest.y);
    }
    for (int i = 0; i < 3; i++) {
        if (w[i] <= 0.0)  // (a small one counts as well: without it the point moves by millimetres)
            continue;
        int b = bone[i];
        Bone a = boneOf(b, false), c = boneOf(b, true);
        vec3 q = transpose(a.m) * (rest - a.o), k = transpose(a.m) * n;
        q.xz *= muscle(b, q.y / a.l);
        if (c.t != 0.0) {
            float v = c.t * smoothstep(0.05, 0.95, q.y / a.l), cv = cos(v), sv = sin(v);
            q = vec3(q.x * cv - q.z * sv, q.y, q.x * sv + q.z * cv);
            k = vec3(k.x * cv - k.z * sv, k.y, k.x * sv + k.z * cv);
        }
        q.y *= c.l / a.l;
        p += (c.o + c.m * q + (b == 1 ? rise : vec3(0))) * w[i];
        m += c.m * k * w[i];
    }
    if (raised > 0.0) {
        // the muscle gathers in the corner between neck and arm, and the armpit is drawn in: no web hangs there
        vec3 gather = normalize(arm - side * chest[0]), d = p - joint - chest * vec3(-0.02 * side, 0.09, 0);
        float k = raised * exp(-dot(d, d) / 0.0025) * smoothstep(-0.05, 0.0, dot(d, gather))
                  * smoothstep(0.02, 0.05, abs(rest.x));
        p += gather * 0.02 * k + chest * vec3(-0.045 * side, 0.01, 0) * pit;
    }
    how.z = p.y;
    vec4 a = pA[int(who)];
    float cs = cos(a.z), sn = sin(a.z);
    wp = vec3(p.x * cs + p.z * sn + a.x, p.y, p.x * sn - p.z * cs + a.y);
    wn = vec3(m.x * cs + m.z * sn, m.y, m.x * sn - m.z * cs);
    vec3 d = wp - cam[0].xyz;
    float f = dot(d, cam[3].xyz);
    vec2 at = vec2(dot(d, cam[1].xyz), dot(d, cam[2].xyz) * cam[1].w) / cam[0].w;
    vec4 o = qt_Matrix * vec4(size * 0.5 * vec2(f + at.x, f - at.y), 0.0, f);
    gl_Position = vec4(o.xy, f - 0.15, f);
    // nobody there; caps are for Christmas, and not for the inferno
    if (a.w < -0.5 || mat_ > 14.5 && (cam[3].w < 0.5 || court > 3.5))
        gl_Position = vec4(0, 0, -2, 1);
}
