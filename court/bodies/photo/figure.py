"""Her figure, out of his: every part is moved by the same rule, so cloth and skin stay together. Bones: folk.vert, armOf"""
import numpy as np

from common import *

IN = .014                            # so much nearer the middle her shoulders are (Joints.js: the same)


def hers(p, bun):
    P, W = p['P'].astype(np.float64), p['W']
    s = np.sign(P[:, 0])
    arm = np.clip(W[:, 6:14].sum(1) + .75 * W[:, 4:6].sum(1), 0, 1)
    y = P[:, 1]
    # arms: thinner round their own middle, then further in
    line = np.array([[1.60, .185, -.018], [1.472, .196, -.018], [1.165, .240, -.030], [.905, .263, .062], [.70, .268, .10]])[::-1]
    ax, az = np.interp(y, line[:, 0], line[:, 1]), np.interp(y, line[:, 0], line[:, 2])
    thin = np.interp(y, [.85, .93, 1.05, 1.165, 1.30, 1.42, 1.50], [.88, .86, .82, .84, .78, .80, .88])
    x_ = s * (ax - IN + (np.abs(P[:, 0]) - ax) * thin)
    z_ = az + (P[:, 2] - az) * thin
    # trunk: shoulders and waist narrower, hips as his; the chest
    wide = np.interp(y, [.55, .95, 1.03, 1.14, 1.30, 1.44, 1.53, 1.58, 1.61, 1.64], [.97, 1.05, 1.02, .83, .87, .91, .91, .85, .90, .98])
    deep = np.interp(y, [.55, .95, 1.03, 1.14, 1.30, 1.44, 1.53, 1.58, 1.61, 1.64], [.98, 1.0, .97, .88, .90, .90, .90, .88, .92, .97])
    x = P[:, 0] * wide
    z = P[:, 2] * deep
    a = np.abs(x)
    front = smooth(.01, .05, z)
    z = z + .034 * front * np.exp(-((a - .064) / .050) ** 2 - np.where(y > 1.315, ((y - 1.315) / .070) ** 2, ((y - 1.315) / .055) ** 2))
    leg = smooth(.60, .50, y)                                     # calves
    x = np.where(leg > 0, s * (.105 + (np.abs(P[:, 0]) - .105) * mix(wide, .90, leg)), x)
    z = mix(z, P[:, 2] * .92, leg * smooth(.27, .32, y))
    foot = smooth(.27, .24, y)                                    # socks and shoes: a little smaller
    x = mix(x, s * (.143 + (np.abs(P[:, 0]) - .143) * .92), foot)
    z = mix(z, P[:, 2] * .92, foot)
    head = smooth(1.60, 1.64, y)
    x, z = mix(x, P[:, 0], head), mix(z, P[:, 2], head)
    P[:, 0], P[:, 2] = mix(x, x_, arm), mix(z, z_, arm)
    if bun and p['name'] in ('hair', 'skin'):
        r = np.hypot(P[:, 0], P[:, 1] - bun[0]) / bun[1]
        P[:, 2] -= .012 * np.sqrt(np.clip(1 - r ** 2, 0, 1)) * smooth(-.02, -.05, P[:, 2])
    p['P'] = P.astype(np.float32)


def grown(P, tri, uv):
    W = np.zeros((len(P), 20))
    W[:, 3] = 1                                                   # it goes with the head
    return {'name': 'hair', 'P': P.astype(np.float32), 'N': normals(P, tri), 'uv': uv, 'W': W, 'tri': tri}


def quads(rows, cols, round_):
    f = [[r * cols + c, r * cols + (c + 1) % cols, (r + 1) * cols + (c + 1) % cols, (r + 1) * cols + c]
         for r in range(rows - 1) for c in range(cols if round_ else cols - 1)]
    return np.array([x for q in f for x in ([q[0], q[1], q[2]], [q[0], q[2], q[3]])])



def rounder(g):
    """a head like an egg, not like a box, and fuller cheeks; what is carved finely (eyes, nose, mouth, ears) stays as it is"""
    for p in g['parts']:
        if p['name'] not in ('skin', 'hair', 'eyes'):
            continue
        P = p['P']
        k = P[:, 1] > 1.735
        y = P[k, 1]
        now = np.interp(y, [1.735, 1.770, 1.790, 1.806, 1.822, 1.832, 1.838, 1.843], [.084, .0845, .084, .0755, .060, .047, .040, .031])
        want = np.interp(y, [1.735, 1.755, 1.770, 1.785, 1.800, 1.815, 1.828, 1.838, 1.843], [.084, .0835, .082, .0785, .0715, .0615, .0485, .034, .024])
        P[k, 0] *= want / now
        x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
        cheek = np.exp(-((y - 1.676) / .022) ** 2 - ((z - .098) / .026) ** 2) * smooth(.034, .052, x)
        jaw = np.exp(-((y - 1.632) / .016) ** 2 - ((z - .085) / .030) ** 2) * smooth(.028, .045, x)
        P[:, 0] += np.sign(P[:, 0]) * (.0030 * cheek + .0015 * jaw)
        P[:, 2] += .0014 * cheek
        by = LIPS_ * np.exp(-((y - 1.647) / .017) ** 2 - (x / .034) ** 2) * smooth(.100, .125, z)      # the mouth further back, and smaller
        P[:, 2] -= .0058 * by
        P[:, 1] -= .20 * by * (y - 1.649)
        P[:, 0] *= 1 - .10 * by
    skin = [p for p in g['parts'] if p['name'] in ('skin', 'hair')]
    o = np.cumsum([0] + [len(p['P']) for p in skin])
    A = np.concatenate([p['P'] for p in skin])
    q, same = np.unique(A.round(6), axis=0, return_inverse=True)
    same = same.ravel()
    t = same[np.concatenate([p['tri'] + i for p, i in zip(skin, o)])]
    e = np.unique(np.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]], t[:, [1, 0]], t[:, [2, 1]], t[:, [0, 2]]]), axis=0)
    n = np.maximum(np.bincount(e[:, 0], minlength=len(q)), 1)[:, None]
    x, y, z = np.abs(q[:, 0]), q[:, 1], q[:, 2]
    ear = smooth(1.35, 1.0, np.hypot((z - .028) / .027, (y - 1.697) / .036)) * smooth(.060, .068, x)
    front = smooth(.108, .122, z) * smooth(1.752, 1.744, y) * smooth(.062, .054, x)
    w = (.55 * smooth(1.600, 1.625, y) * (1 - ear) * (1 - front))[:, None]
    for step in (1, -1.04) * 5:                                   # smooth without getting smaller (Taubin)
        s = np.stack([np.bincount(e[:, 0], q[e[:, 1], i], len(q)) for i in range(3)], 1) / n - q
        N = normals(q, t)
        q = q + w * step * N * (s * N).sum(1, keepdims=True)      # straight in and out: sideways would bend the picture on it
    for p, i in zip(skin, o):
        p['P'][:] = q[same[i:i + len(p['P'])]]


def curtain(g, cast, wave, colour):
    """long loose hair from a parting: over the temples and the ears, on the shoulders and down the back. One sheet with locks and
    waves; the skin under it goes, nobody sees that"""
    rows, cols = 34, 61
    y = np.r_[1.8478, np.linspace(1.8468, 1.78, 8), np.linspace(1.77, 1.42, rows - 9)]
    edge = np.radians(np.interp(y, [1.44, 1.52, 1.60, 1.66, 1.70, 1.73, 1.757, 1.782, 1.80, 1.815, 1.835, 1.853], [50, 56, 62, 64, 60, 53, 45, 37, 28, 17, 6, 4]))
    s = np.linspace(0, 1, cols)
    a = edge[:, None] + (2 * np.pi - 2 * edge[:, None]) * s        # round the head, from her left temple by the back to the right one
    off = np.abs(np.degrees(np.where(a > np.pi, 2 * np.pi - a, a)))
    low = np.interp(off[-1], [50, 75, 95, 125, 150, 180], [1.470, 1.520, 1.545, 1.475, 1.430, 1.420])
    v = np.repeat(np.linspace(0, 1, rows)[:, None], cols, 1)
    Y = np.where(y[:, None] > 1.60, y[:, None], 1.60 - (1.60 - y[:, None]) / (1.60 - 1.42) * (1.60 - low))
    body = [p for p in g['parts'] if p['name'] in ('skin', 'hair', 'jersey')]
    V = np.concatenate([p['P'] for p in body])
    T = np.concatenate([p['tri'] + o for p, o in zip(body, np.cumsum([0] + [len(p['P']) for p in body]))])
    c = np.stack([0 * Y, Y, 0 * Y + .030], -1).reshape(-1, 3)
    d = np.stack([np.sin(a), 0 * a, np.cos(a)], -1).reshape(-1, 3)
    hit = cast(V, T, V, np.zeros((len(V), 1)), c, d, .16)[0].reshape(Y.shape)
    free = np.interp(Y, [1.42, 1.50, 1.56, 1.62, 1.68, 1.72, 1.76], [.112, .112, .108, .103, .098, .09, 0]) * np.interp(off, [50, 90, 140, 180], [.98, 1, 1.02, 1.0])
    hit = np.where(np.isnan(hit), np.where(Y > 1.80, .020, .10), hit)
    lift = .004 + .012 * smooth(0, .10, np.minimum(s, 1 - s)[None]) * smooth(1.853, 1.80, Y)
    r = np.maximum(np.minimum(hit, .150) + lift, free)
    for _ in range(3):                                            # hair spans the hollows
        q = r.copy()
        q[1:-1] = (r[:-2] + 2 * r[1:-1] + r[2:]) / 4
        r = np.maximum(q, np.minimum(hit, .150) + .004)
    down = smooth(1.80, 1.66, Y)
    lock = a * 7.5 + .8 * np.sin(Y * 38 + a * 2)
    r = r + down * (.0065 * np.abs(np.sin(lock)) + wave * np.sin(Y * 74 + 2.2 * np.sin(a * 3))) + .002 * np.abs(np.sin(a * 11)) * (1 - down) * smooth(1.85, 1.82, Y)
    r = r * (1 - .10 * smooth(.90, 1, v))
    r[0] = .0005
    P = c + d * r.reshape(-1, 1)
    P[:, 0] += (down * .004 * np.sin(Y * 74 + a * 2)).ravel()
    for q in g['parts']:
        if q['name'] in ('skin', 'hair'):
            o = np.degrees(np.arctan2(np.abs(q['P'][:, 0]), q['P'][:, 2] - .030))
            under = (o > np.degrees(np.interp(q['P'][:, 1], y[::-1], edge[::-1])) + 16) & (q['P'][:, 1] > 1.645) & (q['P'][:, 1] < 1.838)
            q['tri'] = q['tri'][~under[q['tri']].all(1)]
    p = grown(P, quads(rows, cols, False), plain(g, len(P), colour))
    n = p['N']
    if (n * d).sum(1).mean() < 0:
        p['N'], p['tri'] = -n, p['tri'][:, ::-1]
    loose = smooth(1.60, 1.47, P[:, 1])                           # the ends lie on her shoulders
    p['W'][:, 3], p['W'][:, 1] = 1 - .8 * loose, .8 * loose
    return [p]


def plain(g, n, colour):
    """one colour for n points: a free place in the paint gets it"""
    from bake import raster
    tex = g['paint']
    S = tex.shape[0]
    used = np.zeros((S // 8, S // 8), bool)
    for p in g['parts']:
        used |= raster(p['uv'] * S / 8 - .5, np.zeros(len(p['uv'])), p['tri'], S // 8, S // 8)[1] >= 0
    I = np.pad(used.astype(int).cumsum(0).cumsum(1), ((1, 0), (1, 0)))
    k = 12
    f = I[k:, k:] - I[:-k, k:] - I[k:, :-k] + I[:-k, :-k]
    y, x = np.unravel_index(f.argmin(), f.shape)
    if f[y, x]:
        raise SystemExit('no free place for the hair')
    tex[y * 8:(y + k) * 8, x * 8:(x + k) * 8] = colour
    return np.tile((np.array([x, y]) + k / 2) * 8 / S, (n, 1))
