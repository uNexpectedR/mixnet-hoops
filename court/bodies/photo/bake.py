"""The paint: the pictures laid onto the model, each surface from the view that sees it best."""
import numpy as np

from common import *
from skin import HEAD, headspot, masks, skinny
from view import raster

SIZE = 4096
# where MakeHuman's own unwrap (parts of it: left, bottom, right, top) goes in ours: left, top, width, height in dots
SKIN = {'head': ((.638, .148, .995, .825), (2130, 16, 1950, 3700)), 'body': ((0, .13, .76, .985), (10, 10, 2090, 2351)),
        'handl': ((.355, .008, .558, .20), (2110, 3740, 370, 346)), 'handr': ((.565, .008, .77, .20), (2500, 3740, 370, 346)),
        'feet': ((.02, .008, .37, .175), (2890, 3740, 240, 115)), 'mouth': ((.75, .008, .93, .14), (3150, 3740, 150, 110)),
        'eyes': ((.745, .925, .825, .965), (3320, 3740, 560, 330)), 'lids': ((0, .54, .155, .64), (3150, 3870, 160, 100))}
KIT = {'shirt': (10, 2380, 1300, 760), 'shorts': (10, 3160, 1300, 560), 'shoer': (1330, 2380, 780, 520), 'shoel': (1330, 2920, 780, 520),
       'sockr': (1330, 3460, 380, 260), 'sockl': (1730, 3460, 380, 260)}


def place(uv, rect):
    return np.stack([rect[0] + 1.5 + uv[:, 0] * (rect[2] - 3), rect[1] + 1.5 + (1 - uv[:, 1]) * (rect[3] - 3)], 1)


def blur(a, r):
    """a soft blur: three boxes"""
    if r < 1:
        return a
    for _ in range(3):
        for ax in (0, 1):
            p = np.concatenate([np.repeat(a.take([0], ax), r + 1, ax), a, np.repeat(a.take([-1], ax), r, ax)], ax)
            c = np.cumsum(p, ax, dtype=np.float64)
            n = a.shape[ax]
            a = ((c.take(range(2 * r + 1, 2 * r + 1 + n), ax) - c.take(range(0, n), ax)) / (2 * r + 1)).astype(np.float32)
    return a


def widest(a, r, f=np.maximum):
    for ax in (0, 1):
        o = a.copy()
        for k in range(1, r + 1):
            o = f(o, f(np.roll(a, k, ax), np.roll(a, -k, ax)))
        a = o
    return a


def eroded(m, r):
    return ~widest(~m, r, np.logical_or)


def fill(c, w):
    """where nothing is known: from around, ever wider"""
    if min(c.shape[:2]) <= 2:
        return c / np.maximum(w, 1e-6)[..., None]
    h, k = c.shape[0] // 2 * 2, c.shape[1] // 2 * 2
    a = lambda q: q[:h, :k].reshape(h // 2, 2, k // 2, 2, *q.shape[2:]).sum((1, 3))
    c2, w2 = a(c), a(w)
    s = np.maximum(w2, 1)
    low = fill(c2 / s[..., None], w2 / s)
    up = np.repeat(np.repeat(low, 2, 0), 2, 1)
    if up.shape[:2] != c.shape[:2]:
        up = np.pad(up, ((0, c.shape[0] - up.shape[0]), (0, c.shape[1] - up.shape[1]), (0, 0)), 'edge')
    if c.shape[0] < 1200:
        up = (up + np.roll(up, 1, 0) + np.roll(up, 1, 1) + np.roll(np.roll(up, 1, 0), 1, 1)) / 4
    k = np.clip(w, 0, 1)[..., None]
    return c + up * (1 - k)


def bleed(c, k, times=8):
    """the colours at the edge of a piece go on a little way over it"""
    c, k = c.copy(), k > .5
    for _ in range(times):
        a, n = np.zeros_like(c), np.zeros(k.shape, np.float32)
        for ax in (0, 1):
            for d in (-1, 1):
                m = np.roll(k, d, ax)
                a += np.roll(c, d, ax) * m[..., None]
                n += m
        new = ~k & (n > 0)
        c[new] = a[new] / n[new][:, None]
        k = k | new
    return c, k.astype(np.float32)


def sample(a, q):
    x, y = np.clip(q[..., 0] - .0, 0, a.shape[1] - 1.001), np.clip(q[..., 1], 0, a.shape[0] - 1.001)
    i, j = x.astype(int), y.astype(int)
    u, v = (x - i)[..., None], (y - j)[..., None]
    b = a if a.ndim == 3 else a[..., None]
    o = (b[j, i] * (1 - u) + b[j, i + 1] * u) * (1 - v) + (b[j + 1, i] * (1 - u) + b[j + 1, i + 1] * u) * v
    return o if a.ndim == 3 else o[..., 0]


def depths(P, tri, spot_, where):
    """how near the nearest surface is, in each view"""
    o = []
    for v in range(4):
        q = spot_(P, v) - [500 * v, 0]
        d, _, _ = raster(q, -(P @ LOOK[v]), tri, 1125, 500)
        o.append(widest(d, 1, np.minimum))
    return o


def light(n):
    x, y, z = n[:, 0], n[:, 1], n[:, 2]
    return np.stack([np.ones_like(x), x, y, z, x * y, y * z, x * z, x * x - z * z, y * y], 1)


def unlit(c, n, w, how=.8):
    """takes out the studio's light: what of the brightness follows the way a surface faces"""
    l = np.log(np.maximum(c.mean(1), 4))
    k = np.where(w > .3)[0]
    k = k[::max(1, len(k) // 60000)]
    A, y, m = light(n[k]), l[k], np.ones(len(k))
    for _ in range(6):
        s = np.linalg.solve((A * m[:, None]).T @ A + 1e-2 * len(k) * .01 * np.eye(9), (A * m[:, None]).T @ y)
        r = y - A @ s
        m = 1 / (1 + (r / .15) ** 2)
    f = light(n) @ s
    f -= np.median(f[k])
    return c * np.exp(-np.clip(f, -.7, .5) * how)[:, None], s


def even_hue(c, n, w, how=.85):
    """and what of the hue does"""
    m = np.maximum(c.mean(1, keepdims=True), 4)
    l = np.log(np.maximum(c, 2) / m)
    k = np.where(w > .3)[0]
    k = k[::max(1, len(k) // 60000)]
    A = light(n[k])
    s = np.linalg.solve(A.T @ A + 1e-4 * len(k) * np.eye(9), A.T @ l[k])
    f = light(n) @ s
    f -= np.median(f[k], 0)
    return c * np.exp(-np.clip(f, -.4, .4) * how)


class Paint:
    def __init__(self, scene, naked, body, head):
        self.body, self.head = body.copy(), head
        skin, green, cream = masks(body)
        # the shoe's side panels stay plain
        for x0, x1, y0, y1 in ((770, 836, 1008, 1046), (1664, 1730, 1008, 1046)):
            q = self.body[y0 - 12:y1 + 12, x0 - 12:x1 + 12]
            l = q.mean(2)
            m = np.zeros_like(l)
            m[12:-12, 12:-12] = 1
            m = blur(m, 2)
            top = widest(l, 9)
            top = blur(widest(top, 9, np.minimum), 2)
            tint = np.array([1.002, 1.0, .998])
            keep = np.clip((l - (top - 16)) / 8, 0, 1)
            new = np.minimum(top, 243)[..., None] * tint * .985
            q[:] = q * (1 - m[..., None]) + (q * keep[..., None] + new * (1 - keep[..., None])) * m[..., None]
        dark = (body.max(-1) < 70) & (np.arange(body.shape[0])[:, None] > 440) & (np.arange(body.shape[0])[:, None] < 750)
        soft = lambda m, r: np.clip(blur(eroded(m, r).astype(np.float32), 1) * 2 - 1, 0, 1)
        self.mask = {'skin': soft(skin, 2), 'white': soft(~skin, 2), 'kit': soft((green | dark) & ~widest(cream, 3, np.logical_or), 2), 'any': np.ones(skin.shape, np.float32)}
        bg = np.abs(head - np.array([224, 224, 222])).max(-1) > 24
        self.hmask = soft(bg, 2)
        self.hair = np.zeros(skin.shape, np.float32)                 # of the head's pictures: where hair is, whatever its colour
        self.D = depths(*scene, spot, 0)
        self.HD = depths(*naked, headspot, 0)

    def hairy(self, p, v):
        q = headspot(p, v)
        q[:, 0] = np.clip(q[:, 0] - 500 * v, 1, 498) + 500 * v
        q[:, 1] = np.clip(q[:, 1], 1, 1123)
        return sample(self.hair, q).astype(np.float32)

    def views(self, p, n, kind, power=4, headed=False, only=None, mirror=False):
        """colour and weight of points from the four body or head views"""
        if len(p) > 300000 and not mirror:                        # in portions: it needs much room
            o = [self.views(p[i:i + 300000], n[i:i + 300000], kind, power, headed, only) for i in range(0, len(p), 300000)]
            return np.concatenate([c for c, _ in o]), np.concatenate([w for _, w in o])
        C, Wt, best = np.zeros((len(p), 3)), np.zeros(len(p)), np.zeros(len(p))
        pic, sp, D = (self.head, headspot, self.HD) if headed else (self.body, spot, self.D)
        m = self.hmask if headed else self.mask[kind]
        for v in range(4):
            if only is not None and v not in only:
                continue
            q0, n0 = p, n
            if mirror and v in (1, 3):       # the inner side of a foot is painted as its outer one
                s = -1 if v == 1 else 1
                if p[:, 0].mean() * s < 0:
                    continue
                n0 = n * [np.sign(1), 1, 1]
                n0 = np.stack([np.abs(n[:, 0]) * s, n[:, 1], n[:, 2]], 1)
            f = np.clip(n0 @ LOOK[v], 0, 1)
            q = sp(q0, v)
            x, y = np.clip(q[:, 0] - 500 * v, 1, 498), np.clip(q[:, 1], 1, 1123)
            d = D[v][y.round().astype(int), x.round().astype(int)]
            seen = (-(p @ LOOK[v]) < d + .006 + .016 * (1 - f)) | (mirror and v in (1, 3))
            inside = (q[:, 0] - 500 * v > 2) & (q[:, 0] - 500 * v < 497) & (q[:, 1] < 1122)
            ok = sample(m, np.stack([x + 500 * v, y], 1))
            w = np.maximum(f - .12, 0) ** power * seen * inside * ok
            best = np.maximum(best, np.maximum(f - .12, 0) * seen * inside * ok)
            q[:, 0] = x + 500 * v
            C += sample(pic, q) * w[:, None]
            Wt += w
        return (C / np.maximum(Wt, 1e-12)[:, None]).astype(np.float32), np.minimum(best * 5, 1).astype(np.float32)


def texels(uvd, tri, P, N, rect):
    """for each dot of a part's place in the picture: the point and the direction there"""
    x, y, w, h = rect
    _, who, bar = raster(uvd - [x, y], np.zeros(len(uvd)), tri[0], h, w)
    m = who >= 0
    t = tri[1][who[m]].astype(np.int32)
    b = bar[m]
    at = lambda q: sum(q[t[:, i]].astype(np.float32) * b[:, i:i + 1] for i in range(3))
    return m, at(P), unit(at(N)), (t, b)


def corners(tri):
    e = np.unique(np.sort(np.concatenate([tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]]), 1), axis=0)
    return np.r_[e, e[:, ::-1]]


def evened(c, w, on, same, tri, times, how, tone, hold=None):
    """one skin: what changes slowly over it, bright or dark or of another hue, is the studio's light and comes out; hairs,
    pores, lips and scars stay. w: how sure, and only where there is bare skin; hold: what only follows the whole of it"""
    t, b = on
    n = same.max() + 1
    i = same[t].ravel()
    e = corners(same[tri])
    l = np.log(np.maximum(c, 3), dtype=np.float32)
    bright = l.mean(1)
    k = w = w.astype(np.float32)
    for again in range(3):
        kb = b * (k + np.float32(1e-7))[:, None]
        mid = np.array([np.median(l[k > .5, q]) for q in range(3)])
        s = np.bincount(i, kb.ravel(), n) + 1e-9
        every = np.bincount(i, b.ravel(), n) + 1e-6
        a = np.stack([np.bincount(i, (kb * l[:, q:q + 1]).ravel(), n) for q in range(3)], 1) + 1e-9 * mid
        for _ in range(times):
            s = .5 * s + .5 * np.bincount(e[:, 0], s[e[:, 1]], n) / 6
            every = .5 * every + .5 * np.bincount(e[:, 0], every[e[:, 1]], n) / 6
            a = .5 * a + .5 * np.stack([np.bincount(e[:, 0], a[e[:, 1], q], n) for q in range(3)], 1) / 6
        m = a / s[:, None]
        m = mix(mid, m, smooth(.06, .40, s / every)[:, None]).astype(np.float32)      # in hair nothing is known of the skin
        f = np.stack([sum(m[i[j::3], q] * b[:, j] for j in range(3)) for q in range(3)], 1)
        d = bright - f.mean(1)                                    # what is much darker than around it is hair, not shade
        k = (w * smooth(-.30, -.12, d) * smooth(.40, .22, d)).astype(np.float32)
    del l, kb
    if hold is not None:
        f = mix(f, mid.astype(np.float32), hold[:, None].astype(np.float32))
    return (c * np.exp(np.clip(np.log(np.asarray(tone)) - f, -1.1, 1.3) * how + (1 - how) * (np.log(np.asarray(tone)) - mid))).astype(np.float32)


def eyeball(p, white):
    """drawn, not photographed: sharper than the picture, and dark brown in any light"""
    x, y = np.abs(p[:, 0]) - EYE, p[:, 1] - OPEN[0]
    r = np.hypot(x, y)
    a = np.arctan2(y, x)
    c = np.asarray(white) * (1 - .34 * smooth(.005, .0130, np.abs(x)) - .22 * smooth(.0, .005, y))[:, None]
    ray = .5 + .5 * np.sin(a * 23 + 2 * np.sin(a * 7)) * np.sin(a * 41)
    i = mix(np.array(EYES_[0]), np.array(EYES_[1]), (smooth(IRIS[0], IRIS[0] * .72, r) * (.55 + .45 * ray) * (1 - .4 * smooth(-.002, .004, y)))[:, None])
    i = mix(i, np.array([11., 8, 8]), smooth(IRIS[1] + .0004, IRIS[1] - .0004, r)[:, None])
    c = mix(c, i, smooth(IRIS[0] + .0004, IRIS[0] - .0005, r)[:, None])
    glint = np.hypot(p[:, 0] - np.sign(p[:, 0]) * EYE - .0019, y - .0021)
    c = mix(c, np.array([236., 234, 232]), smooth(.0014, .0007, glint)[:, None])
    lash = y - .0046 * (1 - (x / .0135) ** 2)                      # the lid's shadow, and its lashes
    return c * (1 - .72 * smooth(-.0020, .0002, lash))[:, None]


def flatter(c, w, on, same, tri, times, how):
    """takes out what changes slowly over the cloth or skin: the shadows of arms and hands, the sheen of the lamps"""
    t, b = on
    n = same.max() + 1
    v = same[t]
    l = np.log(np.maximum(c.mean(1), 4))
    l = np.where(w > .3, l, np.median(l[w > .5]))                 # what no picture shows is as the rest
    k = b * np.maximum(w, .02)[:, None]
    a = np.bincount(v.ravel(), (k * l[:, None]).ravel(), n)
    s = np.bincount(v.ravel(), k.ravel(), n)
    e = corners(same[tri])
    for _ in range(times):
        a = .5 * a + .5 * np.bincount(e[:, 0], a[e[:, 1]], n) / 6
        s = .5 * s + .5 * np.bincount(e[:, 0], s[e[:, 1]], n) / 6
    m = a / np.maximum(s, 1e-12)
    f = (m[v] * b).sum(1)
    return c * np.exp(np.clip((np.median(f[w > .5]) - f) * how, -.5, .5))[:, None]


def slow(v, w, on, same, tri, times):
    """a value known in places (w), smooth over the surface, and from there on everywhere"""
    t, b = on
    n = same.max() + 1
    i = same[t]
    k = b * w[:, None]
    a, s = np.bincount(i.ravel(), (k * v[:, None]).ravel(), n), np.bincount(i.ravel(), k.ravel(), n)
    e = corners(same[tri])
    for _ in range(times):
        a = .5 * a + .5 * np.bincount(e[:, 0], a[e[:, 1]], n) / 6
        s = .5 * s + .5 * np.bincount(e[:, 0], s[e[:, 1]], n) / 6
    return ((a / np.maximum(s, 1e-30))[i] * b).sum(1)


def spread(c, w, on, same, tri):
    """what no picture shows takes its colour from its neighbours on the body, whatever is next to it in the unwrap"""
    t, b = on
    n = same.max() + 1
    v = same[t]
    k = b * w[:, None]
    a = np.stack([np.bincount(v.ravel(), (k * c[:, i:i + 1]).ravel(), n) for i in range(3)], 1)
    s = np.bincount(v.ravel(), k.ravel(), n)
    share = np.bincount(v.ravel(), b.ravel(), n)
    know = np.clip(s / np.maximum(share, 1e-6) * 1.5 - .2, 0, 1)[:, None]
    own = a / np.maximum(s, 1e-6)[:, None]
    e = corners(same[tri])
    deg = np.maximum(np.bincount(e[:, 0], minlength=n), 1)[:, None]
    mean = (own * know).sum(0) / know.sum()
    col = own * know + mean * (1 - know)
    for _ in range(600):
        m = np.stack([np.bincount(e[:, 0], col[e[:, 1], i], n) for i in range(3)], 1) / deg
        col = own * know + m * (1 - know)
    f = (col[v] * b[..., None]).sum(1)
    w = np.clip(w, 0, 1)[:, None]
    return c * w + f * (1 - w)
