import QtQuick

// The camera. Over the shooter's shoulder while there is something to throw, and floating round the people the rest of
// the time: before a game from their faces to their backs, round whoever is throwing for those who watch, along with
// the dunker, past the standings. Every shot says where it wants to be, glide() takes the camera there like something
// with a weight, or cuts. It floats by moving the finished picture (Court.qml). While one throws, the eye itself stands
// and the place needn't be painted again.
QtObject {
    id: k
    property var game: null
    property var court: null
    signal cut
    // eye, target, zoom
    property var at: null
    property var speed: [0, 0, 0, 0, 0, 0, 0]
    property string shot: ""
    property bool hard: false
    property real time: 0
    property int whom: -1
    property real since: 0
    property real push: 0
    property real soft: 0
    // a tall window has to stand further back
    readonly property real wide: court ? Math.max(1, 1.15 / court.aspect) : 1

    function reset() {
        at = null;
        shot = "";
        whom = -1;
        push = 0;
    }

    function ease(a, b, x) {
        const t = Math.max(0, Math.min(1, (x - a) / (b - a)));
        return t * t * (3 - 2 * t);
    }

    function mix(a, b, t) {
        return a.map(function (x, i) {
            return x + (b[i] - x) * t;
        });
    }

    // rate: how fast it follows (0: at once); loose: how much it floats; cuts: this shot begins and ends with a cut
    function glide(want, rate, dt, name, loose, cuts) {
        const was = at;
        let jump = at === null;
        if (name !== shot) {
            if (at !== null) {
                jump = cuts || hard || Math.hypot(at[0] - want[0], at[1] - want[1], at[2] - want[2]) > 9;
                if (jump)
                    k.cut();
            }
            shot = name;
            hard = cuts === true;
        }
        if (jump || rate === 0) {
            at = want;
            speed = [0, 0, 0, 0, 0, 0, 0];
        } else {
            const q = [], v = [];
            for (let i = 0; i < 7; i++) {
                const u = speed[i] + (rate * rate * (want[i] - at[i]) - 2 * rate * speed[i]) * dt;
                v.push(u);
                q.push(at[i] + u * dt);
            }
            at = q;
            speed = v;
            if (q.every(function (x, i) {
                return Math.abs(x - want[i]) < 0.004 && Math.abs(v[i]) < 0.02;
            })) {
                at = want;
                speed = [0, 0, 0, 0, 0, 0, 0];
            }
        }
        time += dt;
        soft = jump ? loose : soft + (loose - soft) * Math.min(1, dt * 3);
        const t = time;
        court.over = 1.026;
        court.floatX = soft * (0.0075 * Math.sin(t * 0.43) + 0.0030 * Math.sin(t * 1.01 + 1));
        court.floatY = soft * (0.0062 * Math.sin(t * 0.57 + 2) + 0.0024 * Math.sin(t * 1.23));
        court.grow = 1 + soft * 0.003 * Math.sin(t * 0.37 + 4) + 0.035 * push;
        court.rest = was !== null && was.every(function (x, i) {
            return Math.abs(x - k.at[i]) < 1e-6;
        });
        court.eye = Qt.vector3d(at[0], Math.max(0.45, at[1]), at[2]);
        court.target = Qt.vector3d(at[3], at[4], at[5]);
        court.zoom = at[6];
        court.still = false;
        if (name !== "play" && push !== 0)
            push = push > 0.004 ? push * Math.exp(-dt * 8) : 0;
    }

    // round somebody at x, z: angle 0 from behind them as they look at the ring, half a turn: from the front. ring: how
    // much of the way to it we look
    function round(x, y, z, angle, far, high, ring) {
        const d = Math.max(0.1, Math.hypot(x, z)), ox = x / d, oz = z / d, s = Math.sin(angle), c = Math.cos(angle),
            r = far * wide;
        return [x + (ox * c + oz * s) * r, high, Math.max(-2.3, z + (oz * c - ox * s) * r), x * (1 - ring),
            y * (1 - ring) + 2.85 * ring, z * (1 - ring), 1];
    }

    function shoulder(w, dt) {      // to throw from: near, a little to their right, the ring in the middle
        const r = Math.max(4, Math.hypot(w[1], w[2])), ox = w[1] / r, oz = w[2] / r, run = w[6] > 0 && w[6] < 1 ? 1 : 0;
        push += ((w[5] < 900 && !run ? ease(0, 250, w[5]) * (1 - ease(450, 900, w[5])) : 0) - push)
            * Math.min(1, dt * 8);
        const back = r + (6.3 + 0.7 * run) * (1 + (wide - 1) * 0.5), side = 0.95;
        return [ox * back + oz * side, 3.30 + 0.25 * run, oz * back - ox * side, 0, 1.92, 0, 1];
    }

    function play(w, dt, aiming) {
        glide(shoulder(w, dt), w[6] < 1 ? 3.6 : 5.5, dt, "play", aiming ? 0.35 : 1, false);
    }

    // the countdown: along their faces, round them, and up to where one throws from
    function ready(f, dt) {
        const w = f.who[0], u = 1 - Math.max(0, Math.min(5000, f.left)) / 5000;
        let x = 0, z = 0, n = 0;
        for (const q of f.who)
            if (Math.hypot(q[1] - w[1], q[2] - w[2]) < 4) {
                x += q[1];
                z += q[2];
                n++;
            }
        x /= n;
        z /= n;
        const e = ease(0.02, 0.90, u),
            a = round(x, 1.25, z, 2.75 * (1 - e), 3.1 + 0.35 * n + 2.4 * e, 1.45 + 1.8 * ease(0.35, 0.95, u),
                0.55 * ease(0.30, 0.95, u));
        glide(mix(a, shoulder(w, dt), ease(0.62, 0.98, u)), 5, dt, "ready", 0.6, false);
    }

    function roam(f, among, dt) {      // round one of them, then the next
        since += dt;
        let i = among.indexOf(whom);
        if (i < 0 || since > 8.5 && among.length > 1) {
            whom = among.length ? among[(i + 1) % among.length] : f.who.length ? f.who[0][0] : -1;
            since = 0;
        }
        const w = f.who.find(function (q) {
            return q[0] === k.whom;
        });
        if (!w) {
            glide([0, 4.4, 15 * wide, 0, 2.1, 0, 1], 2, dt, "far", 1, false);
            return;
        }

        // (with whoever stands beside them)
        let x = 0, z = 0, n = 0;
        for (const q of f.who)
            if (Math.hypot(q[1] - w[1], q[2] - w[2]) < 3) {
                x += q[1];
                z += q[2];
                n++;
            }
        x = (x / n + w[1]) / 2;
        z = (z / n + w[2]) / 2;
        const a = 2.25 * Math.sin(time * 0.23 + 0.6);
        glide(round(x, 1.10, z, a, 4.1 + 0.35 * n + 0.5 * Math.sin(time * 0.17), 2.0 + 0.5 * Math.sin(time * 0.31),
            0.22 + 0.13 * Math.cos(a)),
            2.1, dt, "roam", 0.6, false);
    }

    function standings(dt) {
        // no further round, and no nearer, than keeps everybody in the picture
        const a = 0.13 * Math.sin(time * 0.27),
            r = Math.max(9.4 * wide, 6.1 / Math.max(0.40, 0.335 * court.aspect)) + 0.3 * Math.sin(time * 0.19);
        glide([Math.sin(a) * r, 2.6 + 0.4 * Math.sin(time * 0.33), 6.2 + Math.cos(a) * r, 0, 1.72, 5.6, 1], 1.8, dt,
            "standings", 0.6, false);
    }

    // the contest. c: the core's "contest", p: how the dunker stands
    function ringside(c, p, dt) {
        const name = "turn" + c.turn;
        if (name !== shot)
            since = 0;
        since += dt;
        if (c.id === undefined || !p) {
            glide([4 * wide, 3, 13 * wide, 0, 2.1, 2, 1], 2, dt, "nobody", 1, false);
            return;
        }
        const from = c.from || 0, s = from > 0.3 ? -1 : 1, x = p[1], z = p[2], y = 0.92 + p[7] * 0.9,
            portrait = round(x, 0.90, z, s * Math.max(1.15, 2.55 - 0.13 * since), 3.8 + 0.10 * Math.min(8, since),
                1.45 + 0.05 * Math.min(8, since), 0.10);
        if (c.stage === 0) {
            glide(portrait, 2.4, dt, name, 0.7, true);
            return;
        }
        const run = ease(0, c.jump, c.ms), fly = ease(c.jump - 200, c.slam, c.ms),
            down = ease(c.slam + 350, c.slam + 1500, c.ms), a = from + s * (1.02 - 0.22 * fly),
            r = (6.0 - 1.1 * fly) * wide,
            chase = round(x, y, z, s * (0.80 + 0.35 * run), 4.6 + 0.8 * run, 2.0 - 0.5 * run, 0.08 + 0.05 * run),
            near = 0.13 + 0.25 * fly;
        const lane = [Math.sin(a) * r, 1.35 + 0.35 * fly, Math.cos(a) * r, x * (1 - near),
            (y + 0.15 * fly) * (1 - near) + 2.85 * near, z * (1 - near), 1],
            after = round(x, 0.85 + p[7] * 0.7, z, s * (1.25 + 0.9 * ease(c.slam + 900, c.slam + 7000, c.ms)), 4.3,
                1.75, 0.14);
        let want = mix(portrait, chase, ease(-1900, -150, c.ms));
        want = mix(mix(want, lane, ease(0.30, 0.95, run)), after, down);
        glide(want, c.ms > 0 ? 6 : 4, dt, name, 0.5, true);
    }

    // the free throws. The line: nearer than from outside, everybody beside us in the picture
    function line(w, dt) {
        push += ((w[5] < 1100 ? ease(0, 300, w[5]) * (1 - ease(700, 1100, w[5])) : 0) - push) * Math.min(1, dt * 7);
        return [0.92 * wide, 2.72, 4.33 + 4.75 * wide, 0.03, 2.02, 0, 1];
    }

    function free(w, dt, aiming) {
        glide(line(w, dt), 5.5, dt, "play", aiming ? 0.22 : 0.7, false);
    }

    // a round is announced (t 0 to 1): another way round the shooters every time, and up to where one throws from
    function title(n, f, t, dt) {
        let x = 0, k = 0;
        for (const q of f.who) {
            x += q[1];
            k++;
        }
        x /= Math.max(1, k);
        const from = [2.75, -2.3, 3.14, 2.2, -2.8, 3.0][n % 6], high = [1.35, 1.1, 0.85, 1.6, 1.0, 1.2][n % 6],
            e = ease(0.0, 0.94, t),
            a = round(x, 1.30, 4.33, from * (1 - e), 3.0 + 0.40 * k + 1.7 * e, high + 1.5 * e,
                0.12 + 0.55 * ease(0.25, 0.95, t));
        glide(mix(a, line(f.who[0], dt), ease(0.60, 0.97, t)), 0, dt, "title" + n, 0.25, true);
        hard = false;
    }

    // after the ball that everything hangs on
    function chase(b, dt) {
        const u = Math.max(0, Math.min(1, 1 - b[3] / 4.2));
        glide([0.85 - 0.25 * u, 2.35 + 0.55 * u, 7.6 - 3.7 * u, b[1] * 0.5 * (1 - u), 2.35 + 0.6 * u, 0, 1 - 0.10 * u],
            3.6, dt, "chase", 0.2, false);
    }

    // whoever has the round, from the ring's side
    function won(w, t, dt) {
        const e = Math.min(1, t / 2.6);
        glide(round(w[1], 1.35, w[2], Math.PI + (w[1] > 0 ? 1 : -1) * (0.50 - 0.45 * e), 3.9 - 0.5 * e, 1.05 + 0.25 * e,
            0),
            0, dt, "won" + w[0], 0.2, true);
    }

    // the winner's last ball, from beside its way: first the shooter, then after the ball, then up close to the ring
    function best(r, w, b, dt) {
        // out, and along the line towards midcourt
        const d = Math.hypot(r.x, r.z), ox = r.x / d, oz = r.z / d, s = ox > 0.1 ? -1 : 1, tx = oz * s, tz = -ox * s,
            g = ease(0.40, 0.95, r.fly), a = ease(0.0, 0.34, r.fly), out_ = 4.3 - 2.0 * g, side = 3.1 - 1.2 * g;
        const look = [w[1], 1.62, w[2]], to = b ? [b[1], b[2], b[3]] : look, m = mix(mix(look, to, a), [0, 2.86, 0], g);
        glide([ox * out_ + tx * side, 1.75 + 0.75 * a + 0.15 * g, oz * out_ + tz * side, m[0], m[1], m[2],
            0.80 - 0.10 * g],
            0, dt, "best", 0.3, true);
    }

    function bestDunk(r, p, dt) {      // the winner's best, from under the ring
        const from = Math.atan2(r.x, r.z), s = from > 0.01 ? -1 : 1, e = ease(0, 1, r.fly),
            a = from + s * (1.25 - 0.45 * e), d = 4.4 - 0.7 * e;
        glide([Math.sin(a) * d, 1.05 + 0.5 * e, Math.cos(a) * d + 0.3, p[1] * 0.8, 1.35 + p[7] * 0.95 + 0.35 * e,
            p[2] * 0.8, 1.02 - 0.12 * e],
            0, dt, "best", 0.3, true);
    }
}
