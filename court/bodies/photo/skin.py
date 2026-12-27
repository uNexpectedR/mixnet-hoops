"""His skin: MakeHuman's body, moved until its outlines are the ones in the pictures."""
import numpy as np

from common import *



def headspot(p, view):
    ax, s = VIEWS[view]
    return np.stack([view * 500 + HMID[view] + s * p[..., ax] * HEAD, EYES - (p[..., 1] - 1.719) * HEAD], -1)


def skinny(a):
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    return (r - b > 28) & (r > g * 1.12)


def masks(a):
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    skin = skinny(a)
    green = (g - r > 12) & (g >= b)
    cream = (r - b > 10) & (r - b < 48) & (a.min(-1) > 150) & ~skin
    return skin, green, cream


def even(v, k=2):
    v = np.asarray(v, float)
    for _ in range(k):
        q = np.r_[v[:1], v, v[-1:]]
        v = (q[:-2] + 2 * q[1:-1] + q[2:]) / 4
    return v


def slices(P, tri, ys, far=None):
    """the least and the most x and z of the mesh at each height"""
    e = np.concatenate([tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]])
    a, b = P[e[:, 0]], P[e[:, 1]]
    o = np.full((len(ys), 4), np.nan)
    for i, y in enumerate(ys):
        k = (a[:, 1] - y) * (b[:, 1] - y) < 0
        if k.sum() > 2:
            t = (y - a[k, 1]) / (b[k, 1] - a[k, 1])
            q = a[k] + (b[k] - a[k]) * t[:, None]
            o[i] = q[:, 0].min(), q[:, 0].max(), q[:, 2].min(), q[:, 2].max()
    return o


def outlines(body, head):
    """what the pictures say, in metres: rows of (y, ...) for the arm, the leg and the head (his right, x > 0)"""
    skin, _, _ = masks(body)
    m = lambda y: (FLOOR - y) / SCALE
    out = {}
    rows = []
    for y in range(236, 578, 6):
        f, l, b, r = (runs(skin[y, v * 500:v * 500 + 500]) for v in range(4))
        big = lambda q, lo, hi: max([s for s in q if s[0] >= lo and s[1] <= hi], key=lambda s: s[1] - s[0], default=None)
        c = [big(f, 100, 200), big(f, 355, 450), big(b, 80, 175), big(b, 325, 420), big(l, 190, 345), big(r, 155, 330)]
        o = [MID[0] - c[0][0] if c[0] else np.nan, c[1][1] - MID[0] if c[1] else np.nan,
             MID[2] - c[2][0] if c[2] else np.nan, c[3][1] - MID[2] if c[3] else np.nan]
        i = [MID[0] - c[0][1] if c[0] else np.nan, c[1][0] - MID[0] if c[1] else np.nan,
             MID[2] - c[2][1] if c[2] else np.nan, c[3][0] - MID[2] if c[3] else np.nan]
        zf = [MID[1] - c[4][0] if c[4] else np.nan, c[5][1] - MID[3] if c[5] else np.nan]
        zb = [MID[1] - c[4][1] if c[4] else np.nan, c[5][0] - MID[3] if c[5] else np.nan]
        rows.append([m(y)] + [np.nanmedian(q) / SCALE for q in (i, o, zb, zf)])
    out['arm'] = np.array(rows)
    rows = []
    for y in range(764, 906, 8):
        f, l, b, r = (runs(skin[y, v * 500:v * 500 + 500], 20) for v in range(4))
        near = lambda q, side: (max if side > 0 else min)(q, key=lambda s: s[0])
        o = [MID[0] - f[0][0], f[-1][1] - MID[0], MID[2] - b[0][0], b[-1][1] - MID[2]]
        i = [MID[0] - f[0][1], f[-1][0] - MID[0], MID[2] - b[0][1], b[-1][0] - MID[2]]
        # the leg behind joins the nearer one in the side views, on the side of the shin or of the calf
        rows.append([m(y), np.median(i) / SCALE, np.median(o) / SCALE, (MID[1] - l[-1][1]) / SCALE, (MID[1] - l[0][0]) / SCALE])
    out['legraw'] = np.array(rows)
    h = np.abs(head - np.array([224, 224, 222])).max(-1) > 26
    rows = []
    for y in range(282, 860, 4):
        f, l, b, r = (runs(h[y, v * 500:v * 500 + 500], 8) for v in range(4))
        if not all((f, l, b, r)):
            continue
        rows.append([1.719 - (y - EYES) / HEAD, (f[-1][1] - f[0][0]) / 2 / HEAD, (b[-1][1] - b[0][0]) / 2 / HEAD,
                     (HMID[1] - l[-1][1]) / HEAD, (HMID[1] - l[0][0]) / HEAD, (r[0][0] - HMID[3]) / HEAD, (r[-1][1] - HMID[3]) / HEAD])
    out['head'] = np.array(rows)
    return out




# an ear of MakeHuman's body as seen from its side: z and height
EARLINE = np.array([[.0222, 1.707], [.0245, 1.717], [.0295, 1.7245], [.0375, 1.7290], [.0470, 1.7275], [.0560, 1.7190], [.0568, 1.705],
                    [.0560, 1.690], [.0635, 1.674], [.0600, 1.6650], [.0490, 1.6655], [.0385, 1.673], [.0290, 1.689]])


def inpoly(p, poly):
    o = np.zeros(len(p), bool)
    for a, b in zip(poly, np.roll(poly, -1, 0)):
        k = (a[1] > p[:, 1]) != (b[1] > p[:, 1])
        with np.errstate(divide='ignore', invalid='ignore'):
            o ^= k & (p[:, 0] < (b[0] - a[0]) * (p[:, 1] - a[1]) / (b[1] - a[1]) + a[0])
    return o


def edges(tri):
    e = np.unique(np.sort(np.concatenate([tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]]), 1), axis=0)
    return np.r_[e, e[:, ::-1]]


def even3(P, tri, k, times):
    """bumps out, size kept: a step towards the neighbours, a longer one back; k: how much each point takes part"""
    e = edges(tri)
    e = e[k[e[:, 0]] > 0]
    n = np.maximum(np.bincount(e[:, 0], minlength=len(P)), 1)[:, None]
    q = P.copy()
    for i in range(times * 2):
        m = np.stack([np.bincount(e[:, 0], q[e[:, 1], c], len(P)) for c in range(3)], 1) / n
        q += (m - q) * k[:, None] * (.60 if i % 2 == 0 else -.44)
    return q


def lips(P, k):
    """as wide as his, closed, the corners level with the middle"""
    line = FEATURES[1] - MOUTH + .0042
    x, y = np.abs(P[:, 0]), P[:, 1] - line
    at = k * np.exp(-(y / .016) ** 2) * smooth(.06, .085, P[:, 2])
    own = .0385                                                   # where the fit above has left the corners
    f = np.interp(x, [0, own, .062, .2], [0, LIPS, .062, .2])
    up = .0026 * smooth(.016, .034, x) * smooth(.062, .040, x) * np.exp(-(y / .010) ** 2)
    shut = np.where(y < 0, .0011, -.0004) * np.exp(-(y / .004) ** 2) * smooth(.034, .024, x)
    full = .0022 * np.exp(-((y - .0058) / .0038) ** 2) * smooth(.028, .010, x)
    P[:, 0] = np.sign(P[:, 0]) * mix(x, f, at)
    P[:, 1] += (up + shut) * at
    P[:, 2] += full * at


def turn(q, ax, a):
    a = np.asarray(a)[:, None]
    return q * np.cos(a) + np.cross(ax, q) * np.sin(a) + ax * (q @ ax)[:, None] * (1 - np.cos(a))


def fit(b, out):
    P, W, tri = b['P'].copy(), b['W'], b['tri']
    body = np.arange(len(P)) < 13380
    arm = W[:, 4:14].sum(1)
    leg = W[:, 14:20].sum(1)
    head = W[:, 2] + W[:, 3]
    at = lambda T, c, y: np.interp(y, T[np.argsort(T[:, 0]), 0], T[np.argsort(T[:, 0]), c])

    # the head: first the heights of nose, mouth, chin and crown, then its widths and its profile, height by height
    hd = head > .5
    mid = hd & body & (np.abs(P[:, 0]) < .006) & (P[:, 2] > .05)
    k = mid & (P[:, 1] > 1.645) & (P[:, 1] < 1.70)
    nose = P[k][P[k][:, 2].argmax(), 1]
    k = mid & (P[:, 1] < 1.625) & (P[:, 1] > 1.57) & (P[:, 2] > .10)
    chin = P[k][:, 1].min()
    mouth = (b['joint']('oris02', 1, 3)[1] + b['joint']('oris06', 1, 3)[1]) / 2
    top = P[body, 1].max()
    own, pic = [1.50, chin, mouth, nose, 1.719, top], [1.50] + FEATURES
    print('chin mouth nose top', np.round([chin, mouth, nose, top], 4))
    y0 = P[:, 1].copy()
    P[:, 1] = np.where(y0 > 1.5, np.interp(y0, own, pic), y0)
    ear = hd & body & (np.abs(P[:, 0]) > .055) & inpoly(b['P'][:, [2, 1]], EARLINE)
    shell = b['P'].copy()
    et = ear[tri].all(1)
    H = out['head'][::-1]
    ys = H[:, 0]
    wide = (H[:, 1] + H[:, 2]) / 2
    q = (ys > 1.664) & (ys < 1.738)   # there the outline is that of the ears
    wide[q] = np.interp(ys[q], [ys[~q & (ys < 1.7)].max(), 1.70, ys[~q & (ys > 1.7)].min()], [wide[~q & (ys < 1.7)][-1], CHEEK, wide[~q & (ys > 1.7)][0]])
    wide = even(wide) * (1 + (NEAR - 1) * smooth(1.665, 1.705, ys) * smooth(1.835, 1.80, ys))
    back, front = (H[:, 3] + H[:, 5]) / 2, (H[:, 4] + H[:, 6]) / 2
    ht = tri[~et & (hd[tri].all(1) | (P[tri][:, :, 1] > 1.55).all(1))]
    s = slices(P, ht, ys)
    ok = ~np.isnan(s[:, 0]) & ((s[:, 3] - s[:, 2] > .06) | (ys > 1.7))   # (a cut through next to nothing says nothing)
    s = np.stack([np.interp(ys, ys[ok], s[ok, c]) for c in range(4)], 1)
    mw = (s[:, 1] - s[:, 0]) / 2
    mw[q] = np.interp(ys[q], ys[~q], mw[~q])
    mw = even(mw)
    y = P[:, 1]
    f = smooth(1.535, 1.565, y)
    g = lambda v: np.interp(y, ys, v)
    kx = g(wide) / g(mw)
    a = np.abs(P[:, 0])
    eye0, eye1 = .0295, EYE   # the eyes stand apart as in the picture; nose and mouth widen less
    inner = np.interp(a, [0, .012, eye0, .3], [1.0, 1.06, eye1 / eye0, 1.0])
    blend = smooth(.030, .062, a) * 1.0
    face = smooth(.02, .06, P[:, 2]) * smooth(1.60, 1.625, y) * smooth(1.80, 1.75, y)
    nx = P[:, 0] * mix(kx, mix(inner, kx, blend), face)
    nz = g(back) + (P[:, 2] - g(s[:, 2])) / (g(s[:, 3]) - g(s[:, 2])) * (g(front) - g(back))
    use = (y > 1.535) & (hd | (y > 1.55))
    f = f * use
    # the ears keep their form: moved to where they are in the pictures
    P[:, 0] = np.where(ear, P[:, 0], mix(P[:, 0], nx, f))
    P[:, 2] = np.where(ear, P[:, 2], mix(P[:, 2], nz, f))
    k = np.interp(P[:, 1], *CROWN) * hd + ~hd     # a crown is round
    P[:, 0] *= k
    P[:, 2] = (P[:, 2] - .036) * k + .036
    # the ears keep their form and go whole to where the pictures have them; the skin around them follows
    move = P - shell
    for s_ in (-1, 1):
        e = ear & (P[:, 0] * s_ > 0)
        q = shell[e] * [s_, 1, 1]
        lo, hi = np.array([.0655, EARLINE[:, 1].min() + .0015, EARLINE[:, 0].min() + .0008]), q.max(0)
        hi[2] = .0560                                             # (its front edge; the fold before the lobe goes further)
        to = np.stack([EAR[2][0] + (q[:, 0] - lo[0]) / (hi[0] - lo[0]) * EAR[2][1], EAR[0][0] + (q[:, 1] - lo[1]) / (hi[1] - lo[1]) * EAR[0][1],
                       EAR[1][0] + (q[:, 2] - lo[2]) / (hi[2] - lo[2]) * EAR[1][1]], 1)
        move[e] = to * [s_, 1, 1] - shell[e]
    around = ear.copy()
    e = edges(tri)
    for _ in range(4):
        around[e[around[e[:, 0]], 1]] = True
    around &= ~ear & hd & body
    n = np.maximum(np.bincount(e[:, 0], minlength=len(P)), 1)[:, None]
    for _ in range(200):
        m = np.stack([np.bincount(e[:, 0], move[e[:, 1], c], len(P)) for c in range(3)], 1) / n
        move[around] = m[around]
    P[:] = np.where((around | ear)[:, None], shell + move, P)
    P[:] = even3(P, tri, ear + around * .5, ROUND)
    for s_ in (-1, 1):                                            # (and as wide and as high as before)
        e = ear & (P[:, 0] * s_ > 0)
        for c, (a, w) in enumerate((EAR[2], EAR[0], EAR[1])):
            v = P[e, c] * (s_ if c == 0 else 1)
            top_ = (shell + move)[e, c] * (s_ if c == 0 else 1)
            v = v + (top_.max() - v.max()) * smooth(np.median(v), v.max(), v)
            P[e, c] = v * (s_ if c == 0 else 1)
    b['ear'], b['eartri'] = ear, et
    # under the nose: from its tip to the lip in one soft line, the nostrils shallow
    y = P[:, 1]
    k = hd * body * smooth(.026, .018, np.abs(P[:, 0])) * smooth(FEATURES[1] + .010, FEATURES[1] + .016, y) * smooth(FEATURES[2] + .012, FEATURES[2] + .002, y) * smooth(.085, .098, P[:, 2])
    P[:] = even3(P, tri, k, 6)
    lips(P, hd & body)
    x, y = np.abs(P[:, 0]) - EYE, P[:, 1] - (OPEN[0] - OPEN[2])       # the eyes as wide open as his
    g = np.exp(-(x / .019) ** 4 - (y / .0125) ** 4) * smooth(.05, .07, P[:, 2]) * hd
    P[:, 1] += (OPEN[2] + np.where(body, OPEN[1] - 1, 0) * y) * g

    # arms and shoulders
    y = P[:, 1]
    up = ~hd & (P[:, 1] < 1.60)
    A = out['arm'][out['arm'][:, 0] < 1.365]
    for i, sg in ((0, -1), (1, 1)):
        side = (P[:, 0] * sg > 0) & up & body
        ys = np.arange(.905, 1.60, .01)
        t = tri[(W[tri][:, :, [4 + i, 6 + i, 8 + i, 10 + i]].sum((1, 2)) > 1.4)]
        M = P * [sg, 1, 1]
        s = slices(M, t, ys)
        t2 = tri[((M[tri][:, :, 0] > 0).all(1)) & ~hd[tri].any(1)]
        s2 = slices(M, t2, ys)
        g = lambda v, y: np.interp(y, ys[~np.isnan(v)], even(v[~np.isnan(v)]))
        x, z = M[:, 0], M[:, 2]
        # below the armpit both edges are known, above it only the outer one
        lin = at(A, 1, y) + (x - g(s[:, 0], y)) / (g(s[:, 1], y) - g(s[:, 0], y)) * (at(A, 2, y) - at(A, 1, y))
        d = np.interp(y, OUTER[:, 0], OUTER[:, 1]) - g(s2[:, 1], y)
        over = x + d * smooth(.06, .20, x)
        f = smooth(1.33, 1.40, y)
        nx = np.where(y < 1.42, mix(lin, over, f), over)
        zl = at(A, 3, y) + (z - g(s[:, 2], y)) / (g(s[:, 3], y) - g(s[:, 2], y)) * (at(A, 4, y) - at(A, 3, y))
        nz = mix(zl, z, smooth(1.35, 1.50, y))
        k = np.where(y < 1.36, smooth(.1, .6, arm), np.maximum(smooth(.1, .6, arm), smooth(1.36, 1.44, y))) * side
        k = k * smooth(.895, .93, y)
        k = np.where(W[:, 12 + i] > .5, 0, k)
        P[:, 0] = np.where(side, sg * mix(x, nx, k), P[:, 0])
        P[:, 2] = np.where(side, mix(z, nz, k), P[:, 2])

    x = np.abs(P[:, 0])                                           # no shelf where the neck ends
    P[:, 1] -= DIP * smooth(.062, .078, x) * smooth(.112, .088, x) * smooth(1.50, 1.55, P[:, 1]) * smooth(1.62, 1.60, P[:, 1]) * body

    # legs, and socks over them
    L = out['legraw'][(out['legraw'][:, 0] < .53)]
    L = np.r_[L[L[:, 0] > .30], SOCK[:1] + [[.024, .001, -.001, .001, -.001]], SOCK]
    for c in range(1, 5):
        L[:-5, c] = even(L[:-5, c], 1)
    k = (L[:, 0] > .262) & (L[:, 0] < .56)
    o = np.argsort(SHIN[:, 0])
    L[k, 4] = np.interp(L[k, 0], SHIN[o, 0], SHIN[o, 1])
    b['leg'] = L
    for i, sg in ((0, -1), (1, 1)):
        t = tri[(W[tri][:, :, [14 + i, 16 + i]].sum((1, 2)) > 1.4)]
        ys = np.arange(.10, .80, .01)
        M = P * [sg, 1, 1]
        s = slices(M, t, ys)
        g = lambda v, y: np.interp(y, ys[~np.isnan(v)], even(v[~np.isnan(v)]))
        y, x, z = P[:, 1], M[:, 0], M[:, 2]
        k = (leg > .3) & (x > 0) & body & (y < .80)
        nx = at(L, 1, y) + (x - g(s[:, 0], y)) / (g(s[:, 1], y) - g(s[:, 0], y)) * (at(L, 2, y) - at(L, 1, y))
        nz = at(L, 3, y) + (z - g(s[:, 2], y)) / (g(s[:, 3], y) - g(s[:, 2], y)) * (at(L, 4, y) - at(L, 3, y))
        f = smooth(.76, .60, y) * k
        P[:, 0] = np.where(k, sg * mix(x, nx, f), P[:, 0])
        P[:, 2] = np.where(k, mix(z, nz, f), P[:, 2])
    b['P'] = P
    b['N'] = normals(P, tri)
    return b


def hands(b):
    """thumbs along the hand, not away from it; fingers as long as his"""
    P, W, F = b['P'], b['W'], b['F']
    for i, (n, s) in enumerate((('L', -1), ('R', 1))):
        base_, tip = b['joint'](f'finger1-1.{n}', 0, 12 + i), b['joint'](f'finger1-3.{n}', 1, 12 + i)
        want = unit(np.array([-.42 * s, -.90, .10]))
        now = unit(tip - base_)
        ax = np.cross(now, want)
        sn, cs = np.linalg.norm(ax), now @ want
        ax = ax / sn
        w = np.clip(F[:, (0 if i == 0 else 5) + 1], 0, 1)
        w = w * (W[:, 12 + i] > .5)
        full = np.arctan2(sn, cs)
        a = (full * w)[:, None]
        q = P - base_
        P[:] = np.where(w[:, None] > 0, base_ + q * np.cos(a) + np.cross(ax, q) * np.sin(a) + ax * (q @ ax)[:, None] * (1 - np.cos(a)), P)
        h = W[:, 12 + i] > .5
        wrist, d = b['R']['a' + n], b['R']['d' + n]
        l = (P - wrist) @ d
        k = REACH / l[h].max()
        P[h] += d * (l[h] * (k - 1) * smooth(0, .05, l[h]))[:, None]
        stretch = lambda p: p + d * (max((p - wrist) @ d, 0) * (k - 1) * smooth(0, .05, (p - wrist) @ d))
        # the fingers lie side by side and are bent a little, as in a hand that does nothing
        J = b['J'][:, i]                                          # finger, joint
        at_ = [[stretch(b['joint'](f'finger{f}-{j}.{n}', e, 12 + i)) for j, e in ((1, 0), (2, 0), (3, 0), (3, 1))] for f in (2, 3, 4, 5)]
        palm = unit(np.cross(at_[0][0] - at_[3][0], d))
        if palm[0] * s > 0:                                       # it looks at the thigh
            palm = -palm
        for f in range(4):
            js = at_[f]
            along = unit(js[3] - js[0])
            flat_ = unit(along - palm * (along @ palm))
            side = np.arcsin(np.clip(np.cross(flat_, d) @ palm, -1, 1))
            ax = unit(np.cross(along, palm))
            w = np.clip(J[:, f + 1].sum(1), 0, 1)                 # as thick as his
            c = np.where(w > 0)[0]
            q = P[c]
            near_ = None
            for u, v in zip(js[:-1], js[1:]):
                t = np.clip((q - u) @ (v - u) / ((v - u) @ (v - u)), 0, 1)[:, None]
                g = u + t * (v - u)
                near_ = g if near_ is None else np.where((np.linalg.norm(q - g, axis=1) < np.linalg.norm(q - near_, axis=1))[:, None], g, near_)
            P[c] += (q - near_) * (.13 * w[c])[:, None]
            for j in range(3):
                w = np.clip(J[:, f + 1, j:].sum(1), 0, 1)
                o = js[j]
                if j == 0:                                        # together, then bent
                    P[:] = np.where(w[:, None] > 0, o + turn(P - o, palm, side * .85 * w), P)
                    js = [o + turn((q - o)[None], palm, [side * .85])[0] for q in js]
                    ax = turn(ax[None], palm, [side * .85])[0]
                a = np.radians(CURL[f, j])
                P[:] = np.where(w[:, None] > 0, o + turn(P - o, ax, a * w), P)
                js = js[:j + 1] + [o + turn((q - o)[None], ax, [a])[0] for q in js[j + 1:]]
        # and all of it hangs as his does
        want = unit(np.array(HAND) * [s, 1, 1])
        ax = np.cross(d, want)
        a = np.arcsin(np.linalg.norm(ax))
        w = smooth(.35, .95, W[:, 12 + i])
        P[:] = np.where(w[:, None] > 0, wrist + turn(P - wrist, unit(ax), a * w), P)
        # no step where the arm's fit ends
        near = np.exp(-(np.linalg.norm(P - wrist, axis=1) / .034) ** 2) * (W[:, 8 + i:13 + i:2].sum(1) > .5)
        e = edges(b['tri'])
        c = np.maximum(np.bincount(e[:, 0], minlength=len(P)), 1)[:, None]
        for t in range(16):
            m = np.stack([np.bincount(e[:, 0], P[e[:, 1], q], len(P)) for q in range(3)], 1) / c
            P += (m - P) * near[:, None] * (.55 if t % 2 == 0 else -.57)
    # feet small enough for the shoes, shins for the socks
    for s in (-1, 1):
        k = (P[:, 0] * s > 0) & (P[:, 1] < .305) & (W[:, 14:20].sum(1) > .5)
        c = np.array([.1430 * s, 0, -.0400])
        f = mix(1, .87, smooth(.305, .270, P[k, 1]))
        P[k, 0] = c[0] + (P[k, 0] - c[0]) * f
        P[k, 2] = c[2] + (P[k, 2] - c[2]) * f
        low = k & (P[:, 1] < .11)
        t = smooth(.11, .07, P[low, 1])
        P[low, 0] = mix(P[low, 0], s * (.1625 + (P[low, 2] + .04) * .11) + (P[low, 0] - c[0] - (P[low, 2] + .04) * .06 * s) * .62, t)
        P[low, 2] = mix(P[low, 2], c[2] + (P[low, 2] - c[2]) * .80, t)
        P[low, 1] = np.maximum(mix(P[low, 1], P[low, 1] * .75, smooth(-.02, .05, P[low, 2])), .022)
    b['N'] = normals(P, b['tri'])
