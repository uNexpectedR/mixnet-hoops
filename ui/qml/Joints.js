.pragma library
// Where the four people's joints are, from what they're doing: worked out here once a frame, not in play.frag for every
// dot. Metres, in the person's own directions: right, up from the floor, ahead.
function mix(a, b, t) {
    return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
}

function add(a, x, y, z) {
    return [a[0] + x, a[1] + y, a[2] + z];
}

function unit(x, y, z) {
    const l = Math.hypot(x, y, z) || 1;
    return [x / l, y / l, z / l];
}

function from(a, b) {
    return unit(b[0] - a[0], b[1] - a[1], b[2] - a[2]);
}

function smooth(a, b, x) {
    const t = Math.max(0, Math.min(1, (x - a) / (b - a)));
    return t * t * (3 - 2 * t);
}

function bend(a, b, len, way) {      // the knee or the elbow between two ends, the way it bends
    const d = Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]) * 0.5,
        h = Math.sqrt(Math.max(0.0001, len * len - d * d));
    return [(a[0] + b[0]) * 0.5 + way[0] * h, (a[1] + b[1]) * 0.5 + way[1] * h, (a[2] + b[2]) * 0.5 + way[2] * h];
}

function reach(s, a) {
    const l = Math.hypot(a[0] - s[0], a[1] - s[1], a[2] - s[2]), k = Math.min(1, 0.62 / (l || 1));
    return [s[0] + (a[0] - s[0]) * k, s[1] + (a[1] - s[1]) * k, s[2] + (a[2] - s[2]) * k];
}

function flat(d, up) {
    const x = up, z = 1 - up;
    return unit(d[1] * z + 0.001, d[2] * x - d[0] * z, -d[1] * x);
}      // across the palm

// k: [knees, arms (1 over the head, 2 the ball has gone and the hands go after it, below 0 thrown up in joy), stride,
// off the ground]
// g: [the stride's other half, weight on one side, head turned, head up]; c: [hit, -, -, down on the knees]
// m: [dribbling, the hand's height (below 0: nothing in the hands), flexing, who they look like]; f: the dunker's, or
// null
function one(who, k, g, c, m, f, time) {
    const load = k[0], joy = Math.max(0, -k[1]), up = Math.max(0, Math.min(1, k[1])),
        after = Math.max(0, Math.min(1, k[1] - 1)), st = k[2], sp = g[0], j = k[3],
        A = Math.min(1.1, Math.hypot(st, sp)), run = smooth(0.10, 0.50, A), sway = g[1] * (1 - run),
        breath = 0.005 * Math.sin(time * 1.9 + who * 2.1);
    const fore = Math.max(0, st), aft = Math.max(0, -st), look = Math.round(m[3]), W = look > 1 ? 1 : 0, hit = c[0],
        down = c[3], drib = m[0], flex = m[2], rest = Math.max(0, -m[1]) * (1 - joy);
    const H = 0.98 - 0.22 * load + j - 0.045 * A + 0.028 * run * (st * st - sp * sp) / Math.max(0.01, A * A),
        lean = 0.13 * load + 0.13 * run - 0.03 * up + 0.06 * after - 0.05 * joy;
    let pel = [0.036 * sway, H, -0.10 * load], che = [0.012 * sway, H + 0.43 + breath, lean * 0.9],
        hea = [0.020 * sway, H + 0.735 + 0.02 * up + breath, lean + 0.03 - 0.02 * joy];
    if (f) {
        che[2] += f[10];
        hea[2] += f[10] * 1.5;
    }
    // a foot that swings is off the ground, highest while it is still behind; the one that stands goes back under the
    // body
    const swing = Math.max(0, sp), other = Math.max(0, -sp), s1 = st / Math.max(0.05, A),
        wide = 0.15 + 0.05 * joy - 0.040 * run, low = 0.09 + j * 0.92 + 0.025 * run, hop = 0.60 * Math.min(1, j * 6);
    let fL = [-wide, low + swing * (0.21 - 0.11 * s1) + 0.075 * aft, st * 0.40 - 0.035 * (1 - run)],
        fR = [wide, low + other * (0.21 + 0.11 * s1) + 0.075 * fore, -st * 0.40 + 0.045 * (1 - run)];
    const tipL = (0.80 * aft - 0.32 * fore + 0.40 * swing + hop + (f ? 0.5 * f[8] : 0)) * (1 - down),
        tipR = (0.80 * fore - 0.32 * aft + 0.40 * other + hop + (f ? 0.5 * f[9] : 0)) * (1 - down);
    if (f) {
        fL = add(fL, 0.02 * f[8], 0.40 * f[8], -0.36 * f[8]);
        fR = add(fR, 0.02 * f[9], 0.44 * f[9], 0.10 * f[9]);
    }
    che = add(che, 0.05 * hit, -0.04 * hit, -0.17 * hit);
    hea = add(hea, 0.07 * hit, -0.05 * hit, -0.29 * hit);
    if (down > 0) {
        const heave = 0.015 * Math.sin(time * 5);
        pel = mix(pel, [0, 0.50, -0.14], down);
        che = mix(che, [0, 0.88 + heave, 0.08], down);
        hea = mix(hea, [0, 1.15 + heave, 0.27], down);
        fL = mix(fL, [-0.17, 0.10, -0.42], down);
        fR = mix(fR, [0.17, 0.10, -0.42], down);
    }
    const hL = add(pel, -0.10, 0.010 * sway, 0.020 * st), hR = add(pel, 0.10, -0.010 * sway, -0.020 * st),
        kL = mix(bend(hL, fL, 0.465, unit(-0.12, 0.1, 1)), [-0.18, 0.09, 0.05], down),
        kR = mix(bend(hR, fR, 0.465, unit(0.12, 0.1, 1)), [0.18, 0.09, 0.05], down);
    const sL = add(che, -0.212 + 0.034 * W, 0.07 + 0.03 * joy - 0.012 * sway, -0.085 * st),
        sR = add(che, 0.212 - 0.034 * W, 0.07 + 0.03 * joy + 0.012 * sway,
            0.085 * st);      // the shoulders turn against the hips
    const b = mix([0, H + 0.16, 0.36], [0, 2.09 + j, 0.25], up);
    b[2] += 0.10 * Math.sin(up * 3.14159);
    let aL = mix(add(b, -0.17, -0.01, -0.02),
        [-0.25 + 0.05 * aft, H + 0.21 + 0.15 * aft - 0.05 * fore, -st * 0.36 + 0.10], run),
        aR = mix(add(b, 0.17 - 0.12 * up, -0.02 - 0.13 * up, -0.02 - 0.03 * up),
            [0.25 - 0.05 * fore, H + 0.21 + 0.15 * fore - 0.05 * aft, st * 0.36 + 0.10], run);
    const to = function (l, r, t) {
        if (t > 0) {
            aL = mix(aL, l, t);
            aR = mix(aR, r, t);
        }
    };
    to([-0.21, 1.90 + j, 0.30], [0.09, 1.95 + j, 0.43], after);
    to([-0.285 + 0.022 * sway, H - 0.082 + breath, 0.085 + 0.030 * sway],
        look === 3 ? [0.205, H + 0.085, 0.045] : [0.285 + 0.022 * sway, H - 0.082 + breath, 0.085 - 0.030 * sway],
        rest);      // nothing in the hands: they hang, one of the four puts hers on the hip
    to([-0.46, H + 0.98, 0.10], [0.46, H + 0.98, 0.10], joy);
    if (f) {
        aR = reach(sR, mix(aR, [f[0], f[1], f[2]], f[3]));
        aL = reach(sL, mix(aL, [f[4], f[5], f[6]], f[7]));
    }
    to([-0.30, H + 0.08, 0.16], [0.25, m[1], 0.36], drib);
    to([-0.52, H + 0.40, 0.16], [0.50, H + 0.30, 0.05], hit * 0.8);
    to([-0.40, H + 0.80, 0.10], [0.40, H + 0.80, 0.10], flex);
    to([-0.22, 0.34, 0.24], [0.22, 0.34, 0.24], down);
    const eL = bend(sL, aL, 0.30,
        unit(-0.75 + 0.40 * run, -0.65 + 0.6 * up + 0.3 * joy + 0.5 * rest,
            0.25 * up - 0.95 * run - 0.4 * drib - 0.9 * rest)),
        eR = bend(sR, aR, 0.30,
            unit(0.6 - 0.25 * run, -0.75 + 0.65 * up + 0.4 * joy + 0.6 * rest,
                0.45 * up - 0.95 * run - (look === 3 ? 0.45 : 0.9) * rest));
    const dL = from(eL, aL);
    let dR = from(eR, aR);
    if (look === 3) {
        const h = mix(dR, [-0.45, -0.55, 0.70], rest);
        dR = unit(h[0], h[1], h[2]);
    }
    const legs = Math.max(pel[1], kL[1], kR[1], fL[1], fR[1]) + 0.13;      // nothing of the legs is above this
    // the fourth numbers: legs; the head's turn and nod, cos and sin; how the feet are tipped, cos and sin, toes down
    return [pel.concat(legs), che.concat(Math.cos(g[2])), hea.concat(Math.sin(g[2])), hL.concat(Math.cos(g[3])),
        hR.concat(Math.sin(g[3])), kL.concat(Math.cos(tipL)), kR.concat(Math.sin(tipL)), fL.concat(Math.cos(tipR)),
        fR.concat(Math.sin(tipR)), sL.concat(0), sR.concat(0), eL.concat(0), eR.concat(0), aL.concat(0), aR.concat(0),
        dL.concat(0), dR.concat(0), flat(dL, up).concat(0), flat(dR, up).concat(0), from(hL, kL).concat(0),
        from(hR, kR).concat(0)];
}

// -> 21 joints, each 4 x [x y z and a number], a column a person
function all(people, poses, gaits, hurts, moves, flier, time) {
    const four = function (a, i) {
        const r = [0, 0, 0, 0];
        for (let c = 0; c < 4; c++)
            r[c] = a[i * 4 + c] || 0;
        return r;
    }, out = [];
    for (let n = 0; n < 21; n++)
        out.push([0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]);
    for (let i = 0; i < 4; i++) {
        const seat = people[i * 4 + 3];
        if (seat === undefined || seat < -0.5)
            continue;
        const J = one(i, four(poses, i), four(gaits, i), four(hurts, i), four(moves, i),
            flier && Math.round(flier[11]) === i ? flier : null, time);
        for (let n = 0; n < 21; n++)
            for (let c = 0; c < 4; c++)
                out[n][i * 4 + c] = J[n][c];
    }
    return out;
}
