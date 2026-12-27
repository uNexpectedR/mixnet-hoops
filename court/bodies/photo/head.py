"""head.py <model.glb> <front picture> <side picture, looking left>: lays the two pictures of a head on the model, each in one piece. Pairs of
points in man.py (FRONT_, SIDE_) say what belongs where; between them each picture is bent as a thin plate. The two meet
at 45 degrees, where the side picture first takes the light of the front one. The back, and all below the chin, stay."""
import sys

import numpy as np

import bake
import glb
from common import *
from man import ARCH, EDGE, FRONT_, HAIRLINE, KEEP, LONG, MIRROR, SIDE_


def plate(a, b, soft=1e-4):
    """the smoothest map that takes the points a to b"""
    m = a.mean(0)
    s = a.std()
    a = (a - m) / s
    U = lambda d2: .5 * d2 * np.log(np.maximum(d2, 1e-12))
    n = len(a)
    K = U(((a[:, None] - a[None]) ** 2).sum(-1)) + np.eye(n) * soft * n
    Q = np.c_[np.ones(n), a]
    w = np.linalg.solve(np.block([[K, Q], [Q.T, np.zeros((3, 3))]]), np.r_[b, np.zeros((3, 2))])

    def go(p):
        out = []
        for i in range(0, len(p), 100000):
            q = (p[i:i + 100000] - m) / s
            out.append(U(((q[:, None] - a[None]) ** 2).sum(-1)) @ w[:n] + np.c_[np.ones(len(q)), q] @ w[n:])
        return np.concatenate(out)
    return go


def at(img, uv):
    h, w = img.shape[:2]
    x, y = np.clip(uv[:, 0], 0, w - 1.01), np.clip(uv[:, 1], 0, h - 1.01)
    i, j = x.astype(int), y.astype(int)
    u, v = (x - i)[:, None], (y - j)[:, None]
    return (img[j, i] * (1 - u) + img[j, i + 1] * u) * (1 - v) + (img[j + 1, i] * (1 - u) + img[j + 1, i + 1] * u) * v


def main(path, front, side):
    g = path if isinstance(path, dict) else glb.load(path)
    tex = g['paint'].astype(np.float32)
    S = tex.shape[0]
    F, L = (np.fromfile(q, np.uint8).reshape(k, k, 3).astype(np.float32) for q, k in ((front, 512), (side, 1000)))
    tf, ts = np.array(FRONT_, float), np.array(SIDE_, float)
    f_, s_ = plate(tf[:, :2] / 1000, tf[:, 2:]), plate(ts[:, :2] / 1000, ts[:, 2:])
    M, PP, NN, spots = [], [], [], []
    for p in g['parts']:
        if p['name'] not in ('skin', 'hair'):
            continue
        t = p['tri'][p['P'][p['tri']][:, :, 1].max(1) > 1.45]
        if not len(t):
            continue
        m, P, N, _ = bake.texels(p['uv'] * S - .5, (t, t), p['P'], p['N'], (0, 0, S, S))
        spots.append(np.stack(np.where(m), 1))
        PP.append(P)
        NN.append(N)
    P, N, spots = np.concatenate(PP), np.concatenate(NN), np.concatenate(spots)
    was = tex[spots[:, 0], spots[:, 1]]
    x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
    a = at(F, f_(P[:, :2]))
    if MIRROR:                                                    # one half of the picture has the lamp's shine: the other half for both
        a = mix(a, at(F, f_(np.c_[-x, y])), smooth(.010, .026, x)[:, None])
    b = at(L, s_(P[:, [2, 1]]))
    turn = np.degrees(np.arctan2(x, z - .030))
    # the front picture as light as the model's body wants it, the side one as light as the front where they meet
    mid = 45 - 13 * smooth(1.712, 1.730, y)                      # above the brows the side picture knows the hairline better
    cheek = lambda k: np.median(k[(np.abs(turn - 28) < 8) & (np.abs(y - 1.675) < .012)], 0)
    a = a * cheek(was) / cheek(a)
    band = np.abs(turn - mid) < 9
    rows = np.linspace(1.60, 1.84, 49)
    r = []
    for h in rows:
        k = band & (np.abs(y - h) < .012)
        r.append(np.log(np.median(a[k], 0) / np.median(b[k], 0)) if k.sum() > 50 else [np.nan] * 3)
    r = np.array(r)
    k = ~np.isnan(r[:, 0])
    face_ = (rows > 1.625) & (rows < 1.75) & k
    whole = np.median(r[face_], 0)
    r = np.stack([np.interp(rows, rows[k], np.clip(r[k, i], whole[i] - .28, whole[i] + .28)) for i in range(3)], 1)
    r = whole + (r - whole).mean(1, keepdims=True)               # one hue for all of it, only the light changes with height
    r = np.stack([np.convolve(np.pad(r[:, i], 4, 'edge'), np.ones(9) / 9, 'valid') for i in range(3)], 1)
    near = smooth(85, 40, turn)[:, None]
    b = b * np.exp(np.stack([np.interp(y, rows, r[:, i]) for i in range(3)], 1) * near + whole * (1 - near))
    c = mix(a, b, smooth(-6, 6, turn - mid)[:, None])
    # no shine: the game has lamps of its own. What is lighter than the rest of her skin comes down to it and gets its colour
    skin = smooth(.004, -.004, y - np.interp(z, *HAIRLINE.T)) * smooth(.004, -.004, y - np.interp(x, *ARCH.T))
    q = s_(P[:, [2, 1]])                                          # her own hairline, read off the side picture; its last fine hairs stay
    fine = 7 * np.sin(q[:, 0] * .55 + np.sin(q[:, 1] * .09) * 3) + 5 * np.sin(q[:, 0] * .23 + 1)
    own_ = smooth(2, 26, q[:, 1] + fine - np.interp(q[:, 0], *np.array(EDGE).T))
    skin = mix(skin, own_, smooth(20, 28, turn))
    ear = smooth(1.15, .95, np.hypot((z - .028) / .021, (y - 1.697) / .031))
    skin *= smooth(.8, 1.15, np.hypot((x - .038) / .018, (y - 1.719) / .010) + 9 * (z < .11))                 # (not her eyes)
    tone = np.median(c[(np.abs(turn - 30) < 14) & (np.abs(y - 1.680) < .014)], 0)
    l, m = np.maximum(c.mean(1), 1), tone.mean()
    lips = smooth(1.3, .9, np.hypot(x / .032, (y - 1.649) / .0115)) * (z > .10)
    cool = .75 * smooth(20, 45, turn) * (1 - lips) * smooth(.35, .6, l / m)      # and the studio's blue light goes
    c = mix(c, l[:, None] * tone / m, (cool * skin)[:, None])
    top = np.where(l > m, m * (l / m) ** .30, l)
    flat = smooth(.98, 1.20, l / m)[:, None]
    c = mix(c, mix(c * (top / l)[:, None], top[:, None] * tone / m, .85 * flat), skin[:, None])
    # the side of her face is calm: soft light from above, little else
    l = np.maximum(c.mean(1), 1)
    calm = m * (1.0 - .05 * smooth(1.655, 1.610, y))
    still = np.maximum(.62 * smooth(34, 46, turn), .93 * smooth(29, 34, turn) * smooth(1.724, 1.732, y))
    still = np.maximum(still, .6 * smooth(12, 20, turn) * smooth(1.750, 1.760, y))
    still = np.maximum(still, .85 * smooth(36, 46, turn) * smooth(1.650, 1.635, y)) 
    drawn = smooth(.017, .021, x) * smooth(.064, .058, x) * smooth(1.702, 1.708, y) * smooth(1.756, 1.750, y)       # eyes and brows
    drawn = np.maximum(drawn, smooth(.0165, .0145, x) * smooth(.004, .006, x) * smooth(1.6705, 1.6725, y) * smooth(1.681, 1.678, y))            # nostrils
    still = np.maximum(still, mix(.94, .75 * smooth(.55, .74, l / m), drawn)) * skin * (1 - ear) * (1 - lips)     # from in front, too: eyes, brows, nose and lips stay
    c = mix(c, calm[:, None] * tone / m, still[:, None])
    if LONG:                                                      # and her hair of one colour
        c = mix(c, np.asarray(LONG[1], float), (.9 * (1 - skin) * smooth(1.762, 1.775, y))[:, None])
    # what stays: the back of the head, the neck, what looks at the floor
    own = smooth(KEEP[1], KEEP[0], turn) * smooth(1.578, 1.606, y)
    own *= np.maximum(smooth(-.90, -.55, N[:, 1]), smooth(1.612, 1.622, y))
    own *= 1 - smooth(-.012, -.026, z) * smooth(1.715, 1.700, y)              # a bun or a braid in the picture is not her neck
    neck = .88 * smooth(1.47, 1.51, y) * smooth(.150, .115, x)     # one tone from the face down to the shirt
    was = mix(was, tone, (neck * smooth(1.66, 1.62, y))[:, None])
    tex[spots[:, 0], spots[:, 1]] = mix(was, np.clip(c, 0, 255), own[:, None])
    known = np.zeros((S, S), np.float32)
    known[spots[:, 0], spots[:, 1]] = 1
    # a few dots past the edges of each piece of the unwrap
    rest = tex.copy()
    k = known[..., None]
    t = tex * k
    for _ in range(4):
        near_ = [np.roll(np.roll(k, i, 0), j, 1) for i, j in ((0, 1), (0, -1), (1, 0), (-1, 0))]
        n = sum(near_)
        s = sum(np.roll(np.roll(t, i, 0), j, 1) for i, j in ((0, 1), (0, -1), (1, 0), (-1, 0)))
        new = (k < .5) & (n > 0)
        t = np.where(new, s / np.maximum(n, 1), t)
        k = np.maximum(k, new)
    g['paint'] = np.where(k > .5, t, rest)
    return g['paint']


if __name__ == '__main__':
    write(sys.argv[1].replace('.glb', '-head.png'), main(*sys.argv[1:4]))
