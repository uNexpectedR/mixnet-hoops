"""His clothes and shoes: meshes of their own, standing off him, their edges cut where they are in the pictures."""
import numpy as np

from common import *
from skin import even, masks

UP = 1.318                                 # up to here the shirt is a tube, over it a yoke with three holes
tab = lambda pts: (lambda T: lambda c, y: np.interp(y, T[:, 0], T[:, c]))(np.array(sorted(pts)))


def measured(body):
    """the shirt's and the shorts' outlines: height -> half width, front, back"""
    skin, green, cream = masks(body)
    m = lambda y: (FLOOR - y) / SCALE
    longest = lambda q: max(q, key=lambda s: s[1] - s[0])
    o = {'shirt': [], 'shorts': [], 'side': []}
    for y in list(range(336, 484, 4)):
        w = [longest(runs(green[y, v * 500:v * 500 + 500])) for v in (0, 2)]
        l, r = (runs(green[y, v * 500:v * 500 + 500] | skin[y, v * 500:v * 500 + 500]) for v in (1, 3))
        o['shirt'].append([m(y), np.mean([b - a for a, b in w]) / 2 / SCALE, np.mean([MID[1] - l[0][0], r[-1][1] - MID[3]]) / SCALE,
                           np.mean([MID[1] - l[-1][1], r[0][0] - MID[3]]) / SCALE])
    for y in list(range(502, 736, 6)):
        q = [runs(green[y, v * 500:v * 500 + 500] | cream[y, v * 500:v * 500 + 500]) for v in range(4)]
        w = np.mean([q[0][-1][1] - q[0][0][0], q[2][-1][1] - q[2][0][0]]) / 2 / SCALE
        o['shorts'].append([m(y), w, np.mean([MID[1] - q[1][0][0], q[3][-1][1] - MID[3]]) / SCALE,
                            np.mean([MID[1] - q[1][-1][1], q[3][0][0] - MID[3]]) / SCALE])
    for y in range(194, 336, 6):
        l, r = ((green | cream | skin)[y, v * 500:v * 500 + 500] for v in (1, 3))
        l, r = runs(l), runs(r)
        o['side'].append([m(y), np.mean([MID[1] - l[0][0], r[-1][1] - MID[3]]) / SCALE, np.mean([MID[1] - l[-1][1], r[0][0] - MID[3]]) / SCALE])
    for k in o:
        a = np.array(o[k])[::-1]
        if k == 'shorts':                                         # there the hands are before them
            i = (a[:, 0] > .705) & (a[:, 0] < .945)
            a[i, 2] = np.interp(a[i, 0], a[~i, 0], a[~i, 2])
            a[i, 1] = np.interp(a[i, 0], a[~i, 0], a[~i, 1])
        for c in range(1, a.shape[1]):
            a[:, c] = even(a[:, c], 3)
        o[k] = a
    return o


def oval(t, w, d, p):
    """how far a rounded box of half widths w, d reaches in the direction (sin t, cos t)"""
    return (np.abs(np.sin(t) / w) ** p + np.abs(np.cos(t) / d) ** p) ** (-1 / p)




def loop(points, closed, n=240):
    """a smooth line through points, evenly walked"""
    q = np.asarray(points, float)
    if closed:
        q = np.r_[q[-2:], q, q[:3]]
    out = []
    for i in range(1, len(q) - 2):
        a, b, c, d = q[i - 1:i + 3]
        t = np.linspace(0, 1, 12, endpoint=False)[:, None]
        out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    o = np.concatenate(out)
    if closed:
        o = o[12:12 * (len(points) + 1) + 1]
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(o, axis=0), axis=1))]
    t = np.linspace(0, s[-1], n)
    return np.stack([np.interp(t, s, o[:, c]) for c in range(3)], 1)


def flat(d, c):
    """directions onto the plane across c"""
    x = unit(np.cross([0, 1., 0.001], c))
    y = np.cross(c, x)
    k = np.maximum(d @ c, .15)
    return np.stack([d @ x / k, d @ y / k], -1), d @ c > .1


def within(p, poly):
    a, b = poly, np.roll(poly, -1, 0)
    x, y = p[..., 0, None], p[..., 1, None]
    c = (a[:, 1] > y) != (b[:, 1] > y)
    with np.errstate(divide='ignore', invalid='ignore'):
        k = x < (b[:, 0] - a[:, 0]) * (y - a[:, 1]) / (b[:, 1] - a[:, 1]) + a[:, 0]
    return (c & k).sum(-1) % 2 == 1


def cut(grid, inside, wrap, line=None):
    """faces of a grid (rows, columns) where `inside` says so; points next to an edge are moved onto it. grid(r, c)
    gives points for fractional places, so the edge lies on the surface"""
    R, C = inside.shape
    pos = np.stack(np.meshgrid(np.arange(R), np.arange(C), indexing='ij'), -1).astype(float)
    on = np.zeros((R, C), bool)
    best = np.full((R, C), 9.)
    new = pos.copy()
    for dr, dc in ((0, 1), (1, 0), (1, 1), (1, -1)):
        for r in range(R - dr):
            for c in range(C):
                c2 = c + dc
                if not wrap and not 0 <= c2 < C:
                    continue
                if inside[r, c] == inside[r + dr, c2 % C]:
                    continue
                a, b = np.array([r, c], float), np.array([r + dr, c2], float)
                ia = inside[r, c]
                lo, hi = 0., 1.
                for _ in range(12):
                    t = (lo + hi) / 2
                    if line(*(a + (b - a) * t)) == ia:
                        lo = t
                    else:
                        hi = t
                t = (lo + hi) / 2
                at = a + (b - a) * t
                L = np.hypot(dr, dc)
                for (y, x), d, shift in (((r, c), t * L, 0), ((r + dr, c2 % C), (1 - t) * L, c2 % C - c2)):
                    if d < best[y, x] and d < .62:
                        best[y, x] = d
                        new[y, x] = at + [0, shift]
                        on[y, x] = True
    faces = []
    ok = inside | on
    strict = inside & ~on
    for r in range(R - 1):
        for c in range(C if wrap else C - 1):
            q = [(r, c), (r, (c + 1) % C), (r + 1, (c + 1) % C), (r + 1, c)]
            k = [ok[p] for p in q]
            if sum(k) < 3:
                continue
            f = [p for p, g in zip(q, k) if g]
            if not any(strict[p] for p in f):
                m = np.mean([new[p] if abs(new[p][1] - c) < 3 else new[p] + [0, C * np.sign(c - new[p][1])] for p in f], 0)
                if not line(*m):
                    continue
            faces.append([p[0] * C + p[1] for p in f])
    return new, faces


def strap(p):
    """how much the shoulders lift what lies on them: the cloth and the skin under it alike"""
    k = .34 * smooth(1.42, 1.55, p[:, 1]) * smooth(.075, .165, np.abs(p[:, 0]))
    return np.stack([k * (p[:, 0] < 0), k * (p[:, 0] > 0)], 1)


def chest(V, side):
    """a tube has no chest: the two muscles in front, the hollow between them, the cloth falling from them, the blades behind"""
    x, y = np.abs(V[:, 0]), V[:, 1]
    bump = lambda cx, cy, wx, up, down: np.exp(-((x - cx) / wx) ** 2 - np.where(y > cy, ((y - cy) / up) ** 2, ((y - cy) / down) ** 2))
    f = .0085 * bump(.076, 1.372, .046, .062, .040) - .0065 * bump(0, 1.385, .024, .060, .050) - .0045 * bump(.080, 1.285, .050, .035, .060)
    r = .0070 * bump(.082, 1.425, .044, .050, .060) - .0060 * bump(0, 1.38, .022, .10, .12) - .0035 * bump(.075, 1.29, .05, .04, .06)
    mid = np.where(y < side[0, 0], .004, np.interp(y, side[:, 0], (side[:, 1] + side[:, 2]) / 2))
    z = V[:, 2] - mid
    V = V.copy()
    V[:, 2] += f * smooth(.02, .07, z) - r * smooth(-.02, -.06, z)
    return within_side(V, side, 0)


def within_side(V, side, under):
    """no further to the front or back than he is in the side views"""
    x, y = np.abs(V[:, 0]), V[:, 1]
    k = smooth(1.42, 1.45, y) * smooth(1.592, 1.580, y) * (x < .19)
    f, r = (np.interp(y, side[:, 0], side[:, c]) for c in (1, 2))
    z = np.clip(V[:, 2], r + under + .001, f - under)
    V[:, 2] = mix(V[:, 2], z, k)
    return V


def shirt(b, out, head):
    N, P, W, tri = b['N'], b['P'], b['W'], b['tri']
    T, side = out['shirt'], out['side']
    g = lambda c, y: np.interp(y, T[:, 0], T[:, c])
    mid_ = lambda y: (g(2, y) + g(3, y)) / 2
    C = np.array([0, UP, mid_(UP)])
    COLS, YOKE, LOW = 104, 30, 26
    az = np.linspace(0, 2 * np.pi, COLS, endpoint=False)          # 0 in front, a quarter on at his right
    el = np.radians(np.linspace(0, 80, YOKE + 1))
    ray = lambda a, e: np.stack([np.sin(a) * np.cos(e), np.sin(e), np.cos(a) * np.cos(e)], -1)
    trunk = tri[(W[tri][:, :, 6:14].sum((1, 2)) < 1.6) & (W[tri][:, :, 3].sum(1) < 1) & (P[tri][:, :, 1].min(1) > 1.15) & (W[tri][:, :, 14:].sum((1, 2)) < .5)]
    A, E = np.meshgrid(az, el)
    d = ray(A, E).reshape(-1, 3)
    r, _, w = cast(P, trunk, N, W, np.broadcast_to(C, d.shape), d, .42)
    r = r.reshape(A.shape)
    for q in r:                                                   # no skin there: from the neighbours
        k = ~np.isnan(q)
        i = np.arange(COLS)
        q[~k] = np.interp(i[~k], np.r_[i[k] - COLS, i[k], i[k] + COLS], np.r_[q[k], q[k], q[k]])
    skin = r.copy()
    r = r + .008
    tube = oval(az, g(1, UP), (g(2, UP) - g(3, UP)) / 2, 2.5)
    r = mix(tube / np.cos(np.minimum(el, .5))[:, None], r, smooth(0, .45, el)[:, None])
    for _ in range(3):                                            # cloth goes over hollows
        s = r.copy()
        for k in (1, 2, 3, 5):
            s = np.maximum(s, (np.roll(r, k, 1) + np.roll(r, -k, 1)) / 2)
        r[1:] = mix(r, s, .6)[1:]
    # through the edges and outlines seen in the pictures
    mirror = lambda q: np.r_[q, q * [-1, 1, 1]]
    front = [[0, y, z + .001] for y, z, _ in side if y < 1.462]
    rear = [[0, y, z] for y, _, z in side if y < 1.50]
    pts = np.r_[mirror(ARM), mirror(NECK), mirror(RIDGE), front, rear]
    v = pts - C
    want = np.linalg.norm(v, axis=1)
    v = v / want[:, None]

    def lookup(tab_, u):
        e = np.clip(np.degrees(np.arcsin(np.clip(u[..., 1], -1, 1))) / 80 * YOKE, 0, YOKE - 1e-6)
        a = np.mod(np.arctan2(u[..., 0], u[..., 2]) / (2 * np.pi) * COLS, COLS)
        i, j = np.floor(e).astype(int), np.floor(a).astype(int) % COLS
        fe, fa = e - i, a - np.floor(a)
        return ((tab_[i, j] * (1 - fa) + tab_[i, (j + 1) % COLS] * fa) * (1 - fe) + (tab_[i + 1, j] * (1 - fa) + tab_[i + 1, (j + 1) % COLS] * fa) * fe)
    keep = v[:, 1] > -.02
    ring = ray(az[::4], np.zeros(COLS // 4))                      # and the tube below it goes on
    v2 = np.r_[v[keep], ring]
    lr = np.r_[np.log(want[keep] / lookup(r, v[keep])), np.zeros(len(ring))]
    kern = lambda a, b_: np.exp(-(1 - np.clip(a @ b_.T, -1, 1)) / .035)
    sol = np.linalg.solve(kern(v2, v2) + .08 * np.eye(len(v2)), lr)
    r = r * np.exp((kern(d, v2) @ sol).reshape(r.shape))
    r[2:] = np.maximum(r, skin + .0025)[2:]
    for _ in range(2):
        r[1:-1] = (r[1:-1] * 2 + (np.roll(r, 1, 1) + np.roll(r, -1, 1))[1:-1] * .5 + (r[:-2] + r[2:]) * .5) / 4
    armc = {s: unit(np.array([.80 * s, .28, -.06])) for s in (1, -1)}
    arms = {s: flat(unit(loop(ARM, True) * [s, 1, 1] - C), armc[s])[0] for s in (1, -1)}
    neckc = unit(np.array([0, 1., .05]))
    ring3 = np.r_[loop(NECK, False)[1:-1], (loop(NECK, False) * [-1, 1, 1])[::-1]]
    nk = np.r_[NECK, (NECK * [-1, 1, 1])[-2:0:-1]]
    necklace = flat(unit(loop(nk, True) - C), neckc)[0]

    def sewn(u):
        o = np.ones(u.shape[:-1], bool)
        for s in (1, -1):
            q, k = flat(u, armc[s])
            o &= ~(k & within(q, arms[s]))
        q, k = flat(u, neckc)
        return o & ~(k & within(q, necklace))
    # rows: from the roll at the hips up to UP, then the yoke
    hem = lambda a: mix(1.0735, 1.0585, (1 + np.cos(a)) / 2)      # lower in front than behind
    ys = np.r_[np.zeros(6), np.linspace(0, 1, LOW - 5)]

    def place(r_, c_):
        a = c_ / COLS * 2 * np.pi
        if r_ >= LOW:
            e = (r_ - LOW) / YOKE * np.radians(80)
            u = ray(a, e)
            return C + u * lookup(r, u)
        h = hem(a)
        if r_ >= 5:
            y = mix(h + .012, UP, ((r_ - 5) / (LOW - 5)) ** 1.15)
            k = 1.0
        else:                                                     # the roll: under and in, to the shorts' band
            i = r_ / 5
            t = np.pi * .5 * i
            y = h + .012 - .012 * np.sin(np.pi * np.clip(1 - i, 0, 1) * .5) if i > .4 else h + .012 * (1 - i / .4) ** 1
            k = np.interp(i, [0, .2, .4, .7, 1], [.84, .90, .955, .99, 1.0])
        w_ = oval(a, g(1, y), (g(2, y) - g(3, y)) / 2, mix(2.35, 2.5, smooth(1.1, UP, y))) * k
        return np.array([np.sin(a) * w_, y, mid_(y) + np.cos(a) * w_])
    ins = np.ones((LOW + YOKE + 1, COLS), bool)
    ins[LOW:] = sewn(ray(A, E))
    test = lambda r_, c_: True if r_ <= LOW else bool(sewn(ray(c_ / COLS * 2 * np.pi, (r_ - LOW) / YOKE * np.radians(80))[None])[0])
    new, faces = cut(None, ins, True, test)
    V = np.array([place(*q) for q in new.reshape(-1, 2)])
    # where tube and yoke meet, no ridge
    G = V.reshape(LOW + YOKE + 1, COLS, 3)
    free = np.abs(new - np.stack(np.meshgrid(np.arange(LOW + YOKE + 1), np.arange(COLS), indexing='ij'), -1)).sum(-1) < 1e-9
    f = (smooth(1.20, 1.27, G[..., 1]) * smooth(1.44, 1.38, G[..., 1]) * free)[..., None]
    for _ in range(40):
        m = (np.roll(G, 1, 0) + np.roll(G, -1, 0)) / 2
        G = mix(G, m, .5 * f)
    V = chest(G.reshape(-1, 3), side)
    b['side'] = side
    b['yoke'] = (C, lambda u: lookup(r, u), arms, armc, necklace, neckc)
    uv = np.stack([new[..., 1] / COLS, new[..., 0] / (LOW + YOKE)], -1).reshape(-1, 2)
    b['shirtloops'] = [within_side(l, side, 0) for l in (loop(ARM, True), loop(ARM, True) * [-1, 1, 1], loop(nk, True))]
    # how the bones move it: as the skin under it, evened
    dd = V - np.stack([0 * V[:, 0], np.minimum(V[:, 1], UP), 0 * V[:, 0] + C[2]], 1)
    o = np.stack([0 * V[:, 0], np.minimum(V[:, 1], UP), 0 * V[:, 0] + C[2]], 1)
    rr, _, w = cast(P, tri[(W[tri][:, :, 8:14].sum((1, 2)) < .5) & (W[tri][:, :, 3].sum(1) < 1)], N, W, o, unit(dd), .42)
    w[np.isnan(rr)] = 0
    w[:, 14:] = 0
    w[:, 3] = 0
    trunkw = np.zeros_like(w)
    k = smooth(1.02, 1.30, V[:, 1])
    trunkw[:, 0], trunkw[:, 1] = 1 - k, k
    armw = strap(V)
    W2 = trunkw * (1 - armw.sum(1, keepdims=True))
    W2[:, 4:6] = armw
    nk_ = w[:, 2] * .5
    W2 *= (1 - nk_)[:, None]
    W2[:, 2] += nk_
    return {'P': V, 'faces': faces, 'uv': uv, 'W': W2, 'shape': (LOW + YOKE + 1, COLS)}


def shorts(b, out):
    """trousers: two tubes that share the seams in the middle and the line between the legs"""
    T = out['shorts']
    g = lambda c, y: np.interp(y, T[:, 0], T[:, c])
    CROTCH, HEM, TOP = .766, .5725, 1.082
    inn = lambda y: np.interp(y, [.572, .5855, .640, .677, .722, .766], [.0265, .0255, .020, .0150, .0090, .0010])
    A_, B_ = 48, 14                                               # columns outside, and between the legs
    up = np.linspace(TOP, CROTCH, 28)
    low = np.linspace(CROTCH, HEM, 19)[1:]
    ys = np.r_[up, low]
    V, W, uv, faces = [], [], [], []
    index = {}

    def outer(s, y, t):                                           # t: 0 in front, pi behind; the half of one body
        k = np.interp(y, [1.02, 1.045, 1.075, TOP], [1, .985, .97, .955])
        w, zf, zb = g(1, y) * k, g(2, y), g(3, y)
        c, d = (zf + zb) / 2, (zf - zb) / 2 * k
        r = oval(t, w, d, 2.45)
        gather = .0020 * np.cos(24 * t) * smooth(.94, 1.02, y)
        r = r + gather
        return np.array([s * np.sin(t) * r, y, c + np.cos(t) * r])

    def leg(s, y, u):                                             # u: 0..1 outside front to back, 1..2 inside back to front
        x0, x1 = inn(y), g(1, y)
        zf, zb = g(2, y), g(3, y)
        zc, d = (zf + zb) / 2, (zf - zb) / 2
        cx, hw = (x0 + x1) / 2, (x1 - x0) / 2
        a0 = np.radians(-38)                                      # where the seam in front goes down the leg
        t = mix(a0, np.pi - a0, u) if u <= 1 else mix(np.pi - a0, 2 * np.pi + a0, u - 1)
        r = oval(t, hw, d, 2.55)
        return np.array([s * (cx + np.sin(t) * r), y, zc + np.cos(t) * r])

    vent = lambda z, y: y < .629 and abs(z - .0085) < .0405 * (.629 - y) / (.629 - HEM + .001)

    def place(s, r, c):
        y = np.interp(r, np.arange(len(ys)), ys)
        if c <= A_:
            t = c / A_ * np.pi
            p = outer(s, y, t)
            if y < CROTCH:
                q = leg(s, y, c / A_)
                p = mix(p, q, smooth(0, .11, CROTCH - y))
            return p
        u = 1 + (c - A_) / B_
        q = leg(s, y, u)
        f, k = outer(s, CROTCH, 0), outer(s, CROTCH, np.pi)       # the line between the legs
        v = u - 1
        l = k + (f - k) * v
        l[1] = y - .030 * np.sin(np.pi * v) * (y >= CROTCH - 1e-6)
        m = smooth(0, .11, CROTCH - y)
        l2 = l.copy()
        l2[0] = s * .001
        return mix(l2, q, m)

    def weigh(p, s, y):
        t = smooth(.980, .79, y)
        a = smooth(-.050, .050, p[0]) if y > CROTCH - .06 else (1. if s > 0 else 0.)
        if CROTCH - .06 < y < CROTCH + .02:
            k = smooth(CROTCH, CROTCH - .06, y)
            a = mix(smooth(-.05, .05, p[0]), 1. if s > 0 else 0., k)
        w = np.zeros(20)
        w[0] = 1 - t
        w[14], w[15] = t * (1 - a), t * a
        return w
    R = len(ys)
    top = len(up) - 1
    for s in (-1, 1):
        full = A_ + B_
        ins = np.ones((R, full), bool)
        spot_ = lambda r, c: place(s, r, c)
        def test(r, c):
            if c > A_:
                return True
            p = spot_(r, c)
            return not (abs(p[0]) > .10 and vent(p[2], p[1]))
        for r in range(R):
            for c in range(A_ + 1):
                ins[r, c] = test(r, c)
        new, fc = cut(None, ins, False, test)
        ids = -np.ones((R, full), int)
        def vid(r, c):
            if ids[r, c] >= 0:
                return ids[r, c]
            p = place(s, *new[r, c])
            key = None
            if (c in (0, A_) and r <= top) or (r == top and c > A_):
                p[0] = 0
                key = (r, c)
                if key in index:
                    ids[r, c] = index[key]
                    return ids[r, c]
                index[key] = len(V)
            ids[r, c] = len(V)
            V.append(p)
            W.append(weigh(p, s, p[1]))
            uv.append([(0 if s < 0 else .5) + .5 * min(new[r, c][1], full - .5) / full, 1 - new[r, c][0] / (R - 1)])
            return ids[r, c]
        for f in fc:
            rc = [divmod(i, full) for i in f]
            if any(c >= A_ for _, c in rc) and not all(c <= A_ for _, c in rc) and min(r for r, _ in rc) < top:
                continue
            q = [vid(*x) for x in rc]
            faces.append(q[::-1] if s > 0 else q)
        for r in range(top, R - 1):                               # the last column of the inside meets the first
            q = [vid(r, full - 1), vid(r, 0), vid(r + 1, 0), vid(r + 1, full - 1)]
            faces.append(q[::-1] if s > 0 else q)
    b['vent'] = np.array([[.215, HEM, .0085 + .0405], [.215, .629, .0085], [.215, HEM, .0085 - .0405]])
    return {'P': np.array(V), 'faces': faces, 'uv': np.array(uv), 'W': np.array(W), 'hem': HEM}


TOE, BACK = SHOE['toe'], SHOE['heel']      # height -> z of its front and of its back
over = lambda z: np.interp(z, TOE[5:][::-1, 1], TOE[5:][::-1, 0])     # how high it is there


def middle(z, y):
    """where the middle of the right shoe is: the toes point out, the ankle stands further in"""
    return .1555 + (z + .10) * .115 - .004 * np.sin(np.clip((z + .10) / .30, 0, 1) * np.pi) - .0185 * smooth(.035, .140, y) * smooth(.12, .02, z)


def spring(z, y):
    return .010 * smooth(.13, .2025, z) * smooth(.075, .026, y)       # the toe is a little off the floor


def shoe(s):
    COLS, SOLE = 52, .0270
    HW = SHOE['half']
    # rows as far from each other as the instep is long between them
    y = np.linspace(SOLE + .0015, .152, 400)
    l = np.r_[0, np.cumsum(np.hypot(np.diff(y), .75 * np.diff(np.interp(y, *TOE.T))))]
    up = np.interp(np.linspace(0, l[-1], 21), l, y)
    lv = np.r_[0, .004, .012, .020, SOLE - .0005, up]
    V, uv = [], []
    for r in range(len(lv)):
        for c in range(COLS):
            t = c / COLS * 2 * np.pi                              # 0 at the toe
            ct, st = np.cos(t), np.sin(t)
            zc0 = -.034 + .056 * ct
            top = np.interp(zc0, *SHOE['collar'].T)
            y = lv[r] if r < 6 else mix(up[0], top, (lv[r] - up[0]) / (.152 - up[0]))
            zf, zb = np.interp(y, *TOE.T), np.interp(y, *BACK.T)
            zc, a = (zf + zb) / 2, (zf - zb) / 2
            z = zc + a * np.sign(ct) * np.abs(ct) ** .92
            h = np.interp(z, *HW.T)
            h = mix(h, mix(.0405, .0465, smooth(.08, .14, y)), smooth(.040, .130, y) * smooth(.11, .03, z))
            rel = y / max(over(z), .03)                           # over the instep it is narrower on top
            h *= mix(1, .70, smooth(.45, 1.0, rel) * smooth(.0, .07, z))
            x = h * np.sign(st) * np.abs(st) ** .62
            if 1 <= r <= 4:                                       # the sole stands out a little
                k = (1.02, 1.045, 1.05, 1.045)[r - 1]
                x, z = x * k, zc + (z - zc) * (1 + (k - 1) * .3)
            V.append([middle(z, y) + x, y + spring(z, y), z])
            uv.append([c / COLS, .80 * r / (len(lv) + 1)])
    # the collar is padded and turns in
    rim = np.array(V[-COLS:])
    c0 = np.array([.1455, 0, -.040])
    for j, (k, dy) in enumerate(((.965, .0045), (.90, .0035), (.82, -.022))):
        for c in range(COLS):
            p = rim[c]
            V.append([mix(c0[0], p[0], k), p[1] + dy, mix(c0[2], p[2], k)])
            uv.append([c / COLS, .80 * min(len(lv) + j * .5, len(lv) + 1) / (len(lv) + 1)])
    R = len(lv) + 3
    V.append([.172, .003, .045])
    uv.append([.5, 0])
    faces = [[r * COLS + c, r * COLS + (c + 1) % COLS, (r + 1) * COLS + (c + 1) % COLS, (r + 1) * COLS + c] for r in range(R - 1) for c in range(COLS)]
    faces += [[len(V) - 1, (c + 1) % COLS, c] for c in range(COLS)]

    def sheet(rows, box, close=False):
        """points in rows -> faces, looking the way they are wound"""
        o, (n, m) = len(V), (len(rows), len(rows[0]))
        for i, q in enumerate(rows):
            for j, p in enumerate(q):
                V.append(list(p))
                uv.append([box[0] + box[2] * j / (m - 1), box[1] + box[3] * i / (n - 1)])
        faces.extend([[o + i * m + j, o + i * m + j + 1, o + (i + 1) * m + j + 1, o + (i + 1) * m + j] for i in range(n - 1) for j in range(m - 1)])

    # the tongue: a cushion that stands out of the collar in front of the leg
    line = SHOE['tongue']
    e = np.linspace(-1, 1, 9)
    face = lambda y, z, w, d: [[middle(z, y) - q * w, y - .006 * q ** 4, z + d * q ** 4 - .011 * q * q] for q in e]
    rows = [face(y, z, w, 0) for y, z, w in line]
    y, z, w = line[-1]
    rows += [face(y + .0035, z - .003, w * .97, .002), face(y + .0020, z - .007, w * .98, .006), face(y - .012, z - .0085, w * 1.0, .0095), face(y - .040, z + .003, w * 1.0, .0095)]
    sheet(rows, (.02, .83, .40, .15))
    # the laces: cords from eyelet to eyelet, on what is under them
    P0, T0 = np.array(V), np.array([x for f in faces for x in ([f[:3]] if len(f) == 3 else [[f[0], f[1], f[2]], [f[0], f[2], f[3]]])])
    ys = np.interp(np.linspace(0, 1, 7), [0, 1], [.0, 1.])
    a, b = np.array(SHOE['laces'][0]), np.array(SHOE['laces'][1])
    for i, q in enumerate(ys):
        z = mix(a[0], b[0], q)
        w = mix(a[1], b[1], q)
        n = unit(np.array([0, over(z - .012) - over(z + .012) and .024, over(z - .012) - over(z + .012)]))
        x = np.linspace(-w, w, 9)
        mid = np.stack([middle(z, over(z)) + x, 0 * x + over(z), 0 * x + z + .0035 * x / w * (-1) ** i], 1)
        o = mid + n * .05
        r, _, _ = cast(P0, T0, P0, np.zeros((len(P0), 1)), o, np.repeat(-n[None], 9, 0), .09, True)
        r = np.where(np.isnan(r), np.nanmedian(r), r)
        on = o - n * r[:, None]
        on[1:-1] = (on[:-2] + 2 * on[1:-1] + on[2:]) / 4
        along = unit(np.cross([1., 0, 0], n))
        side = lambda k, lift: on + along * k + n * np.where(np.abs(x) > w * .98, -.002, lift)[:, None]
        sheet([side(-.0043, -.0010)[::-1], side(-.0024, .0038)[::-1], side(.0024, .0038)[::-1], side(.0043, -.0010)[::-1]], (.46 + .26 * (i % 2), .82 + .044 * (i // 2), .24, .036))
    V, uv = np.array(V), np.array(uv)
    T = [[f[0], f[1], f[2]] for f in faces]
    # which way they are wound: outwards everywhere
    c = np.cross(V[[t[1] for t in T]] - V[[t[0] for t in T]], V[[t[2] for t in T]] - V[[t[0] for t in T]])
    first = len(faces)
    for lo, hi in pieces(faces, len(V)):
        m = np.array([V[t].mean(0) for t in T[lo:hi]])
        out = m - (m.mean(0) - [0, .01, .012] if lo else m.mean(0))
        if (c[lo:hi] * out).sum() < 0:
            for i in range(lo, hi):
                faces[i] = faces[i][::-1]
    V = V * [s, 1, 1]
    if s < 0:
        faces = [f[::-1] for f in faces]
    W = np.zeros((len(V), 20))
    i = 1 if s > 0 else 0
    k = .55 * smooth(.095, .165, V[:, 1])
    W[:, 18 + i], W[:, 16 + i] = 1 - k, k
    return {'P': V, 'faces': faces, 'uv': uv, 'W': W}


def pieces(faces, n):
    """from which face to which each separate piece goes"""
    o, lo, top = [], 0, -1
    for i, f in enumerate(faces):
        if i and min(f) > top:
            o.append((lo, i))
            lo = i
        top = max(top, max(f))
    return o + [(lo, len(faces))]


def shoepaint(p, d, u, v):
    """a plain shoe of our own, white leather, grey collar and tongue. u, v: where in its unwrap"""
    z, y = p[:, 2], p[:, 1]
    x = np.abs(p[:, 0])
    h = y - spring(z, y)
    a = x - middle(z, h)
    LEATHER, GREY, MID, FLOOR_ = (np.array(q, float) for q in SHOE['colours'])
    c = np.repeat(LEATHER[None], len(p), 0)
    band = lambda q, w, soft=.0006: smooth(w + soft, w - soft, np.abs(q))
    main = v < .81

    def paint(m, q):
        nonlocal c
        q = np.asarray(q, float)
        c = c + (q - c) * np.clip(m, 0, 1)[:, None]

    def seam(q, m):                                               # a cut edge and the stitches beside it
        paint(m * band(q, .0007), LEATHER * .62)
        paint(m * band(q - .0012, .0006, .0008), LEATHER * .90)
        paint(m * band(q - .0030, .00045, .0004), LEATHER * .84)
    upper = smooth(.0268, .0276, h) * main
    top = smooth(.25, .5, d[:, 1] + .5 * np.maximum(d[:, 2], 0)) * smooth(-.02, .0, z)
    # around the toe, and the cap with its holes
    guard = z - (.1500 - 9.0 * a * a) - .9 * (h - .055) * 0
    seam(guard, upper * smooth(.10, .11, z))
    cap = smooth(.0405, .0415, h - .10 * np.maximum(.17 - z, 0)) * upper * smooth(.128, .130, z)
    seam(h - .10 * np.maximum(.17 - z, 0) - .041, upper * smooth(.0, .001, guard))
    gx, gz = (a / .0075) % 1 - .5, ((z - .147) / .0075) % 1 - .5
    paint(cap * top * smooth(.0215, .019, np.abs(a)) * smooth(.152, .1535, z) * smooth(.178, .1765, z) * smooth(.17, .12, np.hypot(gx, gz)), LEATHER * .60)
    # the pieces with the eyelets, the tongue between them
    way = smooth(.018, .020, z) * smooth(.1335, .132, z) * upper * top
    wide = .0125 + .045 * np.maximum(.13 - z, 0) * .14
    paint(way * smooth(wide + .0006, wide - .0006, np.abs(a)), GREY * .93)
    paint(way * band(np.abs(a) - wide, .0009), LEATHER * .60)
    stay = h - np.interp(z, [-.02, .02, .06, .10, .134], [.118, .094, .072, .058, .050])
    seam(stay, upper * smooth(.137, .135, z) * smooth(-.022, -.020, z))
    s_ = (z - .024) / .0163
    row = np.abs(s_ - np.round(s_)) * .0163
    paint(way * smooth(.0024, .0016, np.hypot(row, np.abs(a) - wide - .0065)), LEATHER * .42)
    # quarter, heel
    seam(z - .060 - .55 * (h - .026), upper * smooth(.0, -.001, stay))
    heel = -(z + .058 + .42 * (h - .060))
    seam(heel, upper * smooth(.098, .096, h))
    line = h - np.interp(z, [-.12, -.06, -.045, -.02], [.099, .0955, .0985, .118])
    seam(line, upper * smooth(-.019, -.021, z))
    # the collar
    rim = np.interp(z, *SHOE['collar'].T)
    cuff = h - rim + np.interp(z, [-.10, -.06, -.03, -.01, .0], [.028, .025, .018, .009, .006])
    low = main * smooth(.022, .018, z)
    paint(low * smooth(-.0005, .0005, cuff), GREY)
    paint(low * band(cuff, .0008), GREY * .70)
    paint(low * band(cuff - .009, .0006, .0012), GREY * .90)
    # the sole: cream, a stitched line round it, grey underfoot
    sole = main * (1 - smooth(.0268, .0276, h))
    paint(sole, MID)
    paint(main * band(h - .0272, .0008), MID * .60)
    paint(sole * band(h - .0225, .0005), MID * .80)
    foot = .0085 + .010 * smooth(.14, .20, z)
    paint(sole * smooth(foot + .0005, foot - .0005, h), FLOOR_)
    paint(sole * band(h - foot, .0005), MID * .72)
    ribs = np.abs(((z / .0105) % 1) - .5) * .0105
    paint(sole * smooth(foot - .001, foot - .002, h) * smooth(.0008, .0004, ribs) * smooth(.13, .12, z), FLOOR_ * .62)
    # tongue and laces
    t = (1 - main) * (u < .44)
    paint(t, GREY)
    paint(t * band(np.abs(u - .22) - .175, .004, .004), GREY * .80)
    paint(t * band(u - .22, .0012, .002) * (v < .90), GREY * .86)
    l = (1 - main) * (u >= .44)
    paint(l, LEATHER * [1.0, .995, .97])
    k = ((v - .82) % .044) / .036
    paint(l * band((u * 60 + k * 1.6) % 1 - .5, .07, .10), LEATHER * .90)
    paint(l * (smooth(.20, .04, k) + smooth(.80, .96, k)), LEATHER * .66)
    return c


def lined(m, skin, dark, deep=.030, thick=.003):
    """gives cloth its thickness: every open edge turns in and runs up again on the inside.
    dark: the place in the paint for what is seen of that"""
    P, T, same = m['P'], m['tri'], m['same']
    seen = {}
    for t in T:
        for i in range(3):
            a, b, c = t[i], t[(i + 1) % 3], t[(i + 2) % 3]
            k = tuple(sorted((same[a], same[b])))
            seen[k] = None if k in seen else (a, b, c)
    E = np.array([v for v in seen.values() if v is not None and not 1.0 < P[v[0], 1] < 1.2])   # (the shirt's hem rolls in by itself)
    v, at = np.unique(E[:, :2], return_inverse=True)
    at = at.reshape(-1, 2)
    # towards the cloth, square to its edge
    e = unit(P[E[:, 1]] - P[E[:, 0]])
    q = P[E[:, 2]] - P[E[:, 0]]
    q = unit(q - e * (q * e).sum(1, keepdims=True))
    u, of = np.unique(same[v], return_inverse=True)
    to = np.zeros((len(u), 3))
    for j in (0, 1):
        np.add.at(to, of[at[:, j]], q)
    to = unit(to)[of]
    N, n, o = m['N'][v], len(v), len(P)
    # on the shoulders it lies on the skin: from there the edge goes straight to it
    k = np.where(P[v, 1] > 1.2)[0]
    N = N.copy()
    N[k] = unit(P[v][k] - [0, UP, -.012])                         # (evener than the slivers' own)
    r, _, _ = cast(skin[0], skin[1], skin[0], np.zeros((len(skin[0]), 1)), P[v][k] + N[k] * .004, -N[k], .034, True)
    r = np.where(np.isnan(r), .014, r)
    by = np.exp(-(np.linalg.norm(P[v][k][:, None] - P[v][k][None], axis=2) / .012) ** 2)
    r = by @ r / np.maximum(by.sum(1), 1e-9)
    thick, deep = np.full((n, 1), thick), np.full((n, 1), deep)
    thick[k, 0], deep[k] = np.clip(r - .004 + .002, .003, .016), 0
    rings = [P[v], P[v] - N * thick, P[v] - N * (thick + .0005) + to * deep]
    m['P'] = np.concatenate([P] + rings)
    m['N'] = np.concatenate([m['N'], unit(N * .5 - to), unit(-N - to * .4), -N])
    m['W'] = np.concatenate([m['W']] + [m['W'][v]] * 3)
    m['dots'] = np.concatenate([m['dots']] + [np.repeat(np.array([dark], float), n, 0)] * 3)
    m['same'] = np.concatenate([same] + [same[v]] * 3)
    a, b = at.T + o
    new = [np.stack(x, 1) for r in (0, n) for x in ((b + r, a + r, a + r + n), (b + r, a + r + n, b + r + n))]
    m['tri'] = np.concatenate([T] + new)


def sock(b, s):
    L = b['leg']
    o = np.argsort(L[:, 0])
    g = lambda c, y: np.interp(y, L[o, 0], L[o, c])
    COLS = 40
    ys = np.r_[.254, .2695, .2705, .267, np.linspace(.258, .105, 12)]
    off = np.r_[-.0035, -.0015, .0005, .0014, np.full(12, .0008)]
    V, uv = [], []
    for r, y in enumerate(ys):
        yy = min(y, .257)
        x0, x1, zb, zf = (g(c, yy) for c in (1, 2, 3, 4))
        for c in range(COLS):
            t = c / COLS * 2 * np.pi
            q = oval(t, (x1 - x0) / 2, (zf - zb) / 2, 2.15) + off[r]
            tilt = (.0075 * np.cos(t)) * smooth(.20, .262, y)      # higher in front
            V.append([s * ((x0 + x1) / 2 + np.sin(t) * q), y + tilt, (zf + zb) / 2 + np.cos(t) * q])
            uv.append([c / COLS, 1 - r / (len(ys) - 1)])
    faces = []
    for r in range(len(ys) - 1):
        for c in range(COLS):
            q = [r * COLS + c, r * COLS + (c + 1) % COLS, (r + 1) * COLS + (c + 1) % COLS, (r + 1) * COLS + c]
            faces.append(q[::-1] if s > 0 else q)
    V = np.array(V)
    W = np.zeros((len(V), 20))
    i = 1 if s > 0 else 0
    k = .75 * smooth(.165, .095, V[:, 1])
    W[:, 18 + i], W[:, 16 + i] = k, 1 - k
    return {'P': V, 'faces': faces, 'uv': np.array(uv), 'W': W}


def inside(b, out):
    """the skin under the clothes stays under them"""
    P, W = b['P'], b['W']
    S, T = out['shirt'], out['shorts']
    y = P[:, 1]
    trunk = (W[:, 4:14].sum(1) < .3) & (y > .77) & (y < 1.34)
    g = lambda q, c: np.interp(y, q[:, 0], q[:, c])
    k = smooth(1.03, 1.07, y)
    w, f, r = (mix(g(T, c), g(S, c), k) for c in (1, 2, 3))
    pinch = 1 - .05 * smooth(1.00, 1.03, y) * smooth(1.12, 1.09, y)
    c, d = (f + r) / 2, (f - r) / 2
    dx, dz = P[:, 0], P[:, 2] - c
    t = np.arctan2(dx, dz)
    most = oval(t, w * pinch, d * pinch, 2.4) - .013
    own = np.hypot(dx, dz)
    f = np.where(trunk & (own > most), most / np.maximum(own, 1e-9), 1)
    P[:, 0], P[:, 2] = dx * f, c + dz * f
    b['N'] = normals(P, b['tri'])


def close(b, shirt):
    """the skin lies right under the shirt's edges, and nowhere through it"""
    C, _, _, _, neck, neckc = b['yoke']
    P, W = b['P'], b['W']
    t = np.array([x for f in shirt['faces'] for x in ([f[:3]] if len(f) == 3 else [[f[0], f[1], f[2]], [f[0], f[2], f[3]]])])
    k = np.where((P[:, 1] > 1.09) & (P[:, 1] < 1.62) & (W[:, 3] < .3) & (W[:, 6:14].sum(1) < .5))[0]
    for _ in range(2):
        o = np.stack([0 * P[k, 0], np.minimum(P[k, 1], UP), 0 * P[k, 0] + C[2]], 1)
        v = P[k] - o
        l = np.linalg.norm(v, axis=1)
        u = v / l[:, None]
        r, _, _ = cast(shirt['P'], t, shirt['P'], np.zeros((len(shirt['P']), 1)), o, u, .5, True)
        ok = ~np.isnan(r)
        a = smooth(.30, .10, W[k, 6:14].sum(1)) * smooth(1.30, 1.34, P[k, 1])
        d = np.where(ok, np.maximum(np.clip(r - .0065 - l, 0, .04) * a, 0) + np.minimum(r - .0065 - l, 0), 0)
        P[k] += u * d[:, None]
    k_ = np.where((W[:, 3] < .3) & (P[:, 1] < 1.60) & (W[:, 6:14].sum(1) < .5))[0]
    P[k_] = within_side(P[k_], b['side'], .006)
    # skin under the cloth goes with it, and from its edge on more and more with the arm
    loose = np.zeros(len(P))
    for i, s in ((0, -1), (1, 1)):
        q = np.where((P[:, 0] * s > .0) & (P[:, 1] > 1.22) & (P[:, 1] < 1.62) & (W[:, 3] < .05) & (W[:, 12 + i] < .01))[0]
        line = loop(ARM, True) * [s, 1, 1]
        d = np.linalg.norm(P[q][:, None] - line[None], axis=2).min(1)
        u, on = flat(unit(P[q] - C), b['yoke'][3][s])
        out_ = on & within(u, b['yoke'][2][s])
        f = np.where(out_, smooth(.004, .062, d), 0)
        far = P[q, 0] * s > .200                                  # the arm itself, wherever it is seen from the chest
        f = np.where(far & ~out_, smooth(.004, .062, d), f)
        arm = W[q, 6 + i] + W[q, 8 + i] + W[q, 10 + i]            # its inside, beside the ribs
        f = np.maximum(f, smooth(.50, .95, arm) * smooth(.002, .034, d) * (out_ | (P[q, 1] < 1.36)))
        f = np.maximum(f, smooth(.02, .35, W[q, 2]))              # and the neck
        a = strap(P[q])
        y = smooth(1.02, 1.30, P[q, 1])
        w = np.zeros((len(q), 20))
        w[:, 1] = y * (1 - a.sum(1))
        w[:, 0] = (1 - y) * (1 - a.sum(1))
        w[:, 4:6] = a
        W[q] = mix(w, W[q], f[:, None])
        # a raised arm draws all the skin around the armpit along, not a sharp fold of it
        pit = np.exp(-(np.linalg.norm((P[q] - [.185 * s, 1.385, -.015]) * [1, .8, .8], axis=1) / .085) ** 4)
        loose[q] = pit * smooth(.0, .028, d) * smooth(-.105, -.060, P[q, 2]) * (out_ | far | (arm > .5))
    # between what was moved and what was not: evenly
    e = b['tri']
    e = np.unique(np.sort(np.concatenate([e[:, [0, 1]], e[:, [1, 2]], e[:, [2, 0]]]), 1), axis=0)
    e = np.r_[e, e[:, ::-1]]
    f = np.zeros(len(P))
    f[k] = smooth(1.30, 1.36, P[k, 1]) * smooth(1.60, 1.56, P[k, 1])
    deg = np.maximum(np.bincount(e[:, 0], minlength=len(P)), 1)[:, None]
    for _ in range(40):
        m = np.stack([np.bincount(e[:, 0], W[e[:, 1], c], len(P)) for c in range(20)], 1) / deg
        W[:] = mix(W, m, (loose * .8)[:, None])
    # behind, the skin next to the armhole stays with the cloth, or a raised arm pulls it off and one looks into the shirt
    for i, s in ((0, -1), (1, 1)):
        q = np.where((P[:, 0] * s > .10) & (P[:, 2] < -.045) & (P[:, 1] > 1.30) & (P[:, 1] < 1.50) & (W[:, 3] < .05))[0]
        d = np.linalg.norm(P[q][:, None] - (loop(ARM, True) * [s, 1, 1])[None], axis=2).min(1)
        c = np.zeros((len(q), 20))
        y, a = smooth(1.02, 1.30, P[q, 1]), strap(P[q])
        c[:, 1], c[:, 0], c[:, 4:6] = y * (1 - a.sum(1)), (1 - y) * (1 - a.sum(1)), a
        W[q] = mix(W[q], c, (smooth(.041, .013, d) * smooth(-.045, -.075, P[q, 2]) * smooth(.206, .177, P[q, 0] * s))[:, None])
    # and the arm's side of the armpit once more, softly; the shirt's side stays, or skin comes through the cloth
    r = np.minimum(*[np.linalg.norm((P - [.215 * s, 1.385, -.02]) * [1, .7, .9], axis=1) for s in (-1, 1)])
    soft = smooth(.10, .04, r) * smooth(.30, .6, W[:, 4:8].sum(1)) * .7
    for _ in range(50):
        m = np.stack([np.bincount(e[:, 0], W[e[:, 1], c], len(P)) for c in range(20)], 1) / deg
        W[:] = mix(W, m, soft[:, None])
    loose = np.maximum(loose, soft)
    W[(W < .004) & (loose > 0)[:, None]] = 0
    W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
    for i in range(6):
        m = np.stack([np.bincount(e[:, 0], P[e[:, 1], c], len(P)) for c in range(3)], 1) / deg
        P[:] = mix(P, m, (f * (.45 if i % 2 == 0 else -.47))[:, None])
    b['N'] = normals(P, b['tri'])
