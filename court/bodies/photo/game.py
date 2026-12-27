"""game.py <player-1.glb>: the model -> what the game draws. ui/qml/player.png holds its points and in which order to
walk them (a strip of triangles), ui/qml/player-paint.png its paint: skin, socks and shoes in colour; of the kit only
its folds (red: 0.5 is even) and its light seams (green), so that the game's own colours go on it. See ../README.md"""
import os
import sys

import numpy as np

import bake
import glb
from figure import curtain, hers, rounder
from common import BUN, FEMALE, FRONT_, LONG, PLAYER, cast, normals, unit, write

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../ui/qml/')
MAT = {'skin': 1, 'eyes': 2, 'hair': 3, 'jersey': 4, 'shorts': 5, 'socks': 6, 'shoes': 7, 'hat': 15, 'ball': 16}
LO, SPAN = np.array([-.9, -.05, -.4]), 2.1


def halves(a, k):
    h, w = a.shape[0] // k, a.shape[1] // k
    return a[:h * k, :w * k].reshape(h, k, w, k, -1).mean((1, 3))


def hidden(g):
    """skin that clothes always cover: nobody needs to draw it"""
    kit = [p for p in g['parts'] if p['name'] in ('jersey', 'shorts', 'socks', 'shoes')]
    P, T, o = [], [], 0
    for p in kit:
        P.append(p['P'])
        T.append(p['tri'] + o)
        o += len(p['P'])
    P, T = np.concatenate(P), np.concatenate(T)
    for p in g['parts']:
        if p['name'] != 'skin':
            continue
        q, same = np.unique(p['P'].round(6), axis=0, return_inverse=True)
        same = same.ravel()
        N = np.zeros_like(q)
        np.add.at(N, same, p['N'])
        N = unit(N)
        arm = np.zeros(len(q))
        np.maximum.at(arm, same, p['W'][:, 6:14].sum(1))          # (an arm beside the shorts is not in them)
        k = np.where((q[:, 1] < 1.60) & (arm < .02))[0]
        r, _, _ = cast(P, T, P, np.zeros((len(P), 1)), q[k] - N[k] * .002, N[k], .09, True)
        under = np.zeros(len(q), bool)
        under[k] = ~np.isnan(r)
        t = same[p['tri']]
        wide = (q[:, 1] > 1.26) & (q[:, 1] < 1.52) & (np.abs(q[:, 0]) > .10)      # more around the armholes: arms go up
        for i in range(4):                                        # a margin at the edges: cloth moves
            seen = np.unique(t[(~under[t]).any(1)])
            under[seen if i == 0 else seen[wide[seen]]] = False
        under |= (q[:, 1] > .68) & (q[:, 1] < 1.20) & (arm < .02)       # nor when a knee comes up
        under |= (q[:, 1] < .115)                                 # feet
        p['tri'] = p['tri'][~under[t].all(1)]


def calm(g):
    """the pictures hold the small folds and some of the shade: the light needs the large shape only"""
    for p in g['parts']:
        if p['name'] not in ('skin', 'hair'):
            continue
        q, same = np.unique(p['P'].round(6), axis=0, return_inverse=True)
        same = same.ravel()
        e = same[p['tri']]
        e = np.concatenate([e[:, [0, 1]], e[:, [1, 2]], e[:, [2, 0]]])
        e = np.r_[e, e[:, ::-1]]
        N = np.zeros_like(q)
        np.add.at(N, same, p['N'])
        first = N = unit(N)
        for _ in range(14):
            M = np.zeros_like(N)
            np.add.at(M, e[:, 0], N[e[:, 1]])
            N = unit(N + unit(M))
        head = np.clip((q[:, 1] - 1.55) / .06, 0, 1)[:, None]
        ear = (np.abs(q[:, 0]) > .067) & (np.abs(q[:, 1] - 1.700) < .045) & (np.abs(q[:, 2] - .026) < .040)
        N[ear] = unit(N[ear] * .4 + np.sign(q[ear][:, :1]) * [[1, 0, .2]])
        pit = np.minimum(*[np.linalg.norm((q - [.200 * s, 1.385, -.02]) * [1, .8, .8], axis=1) for s in (-1, 1)])
        pit = 1 - np.clip((pit[:, None] - .05) / .06, 0, 1)            # (an armpit folds enough by itself)
        p['N'] = unit(first + (N - first) * (.25 + .55 * np.maximum(head, pit)))[same]


def strip(T):
    """the triangles as one long strip: walked from one to its neighbour as long as there is one"""
    edges = {}
    for i, t in enumerate(T.tolist()):
        for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])):
            edges.setdefault((min(a, b), max(a, b)), []).append(i)
    T = T.tolist()
    left = [True] * len(T)

    def next_(a, b, me):
        for i in edges[(min(a, b), max(a, b))]:
            if left[i] and i not in me:
                return i
        return -1

    def walk(i, r):
        t = T[i]
        s = [t[r], t[(r + 1) % 3], t[(r + 2) % 3]]
        me = {i}
        while True:
            j = next_(s[-2], s[-1], me)
            if j < 0:
                return s, me
            me.add(j)
            s.append(next(v for v in T[j] if v != s[-2] and v != s[-1]))
    out = []
    for i in range(len(T)):
        if not left[i]:
            continue
        s, me = max((walk(i, r) for r in range(3)), key=lambda q: len(q[0]))
        # and backwards from its beginning
        s2, me2 = s[::-1], set(me)
        while True:
            j = next_(s2[-2], s2[-1], me2)
            if j < 0:
                break
            me2.add(j)
            s2.append(next(v for v in T[j] if v != s2[-2] and v != s2[-1]))
        s, me = s2, me2
        for j in me:
            left[j] = False
        if out:
            out += [out[-1], s[0]]
        out += s
    return out


def hat(g):
    """for Christmas: a cap on his hair"""
    skull = [p for p in g['parts'] if p['name'] in ('skin', 'hair')]
    V = np.concatenate([p['P'] for p in skull])
    t = np.concatenate([p['tri'] + o for p, o in zip(skull, np.cumsum([0] + [len(p['P']) for p in skull]))])
    t = t[V[t][:, :, 1].min(1) > 1.70]
    C = 48
    a = np.arange(C) / C * 2 * np.pi
    rows, uv = [], []
    for lift, dy in ((.004, .060), (.013, .058), (.019, .066), (.019, .080), (.013, .086), (.009, .088), (.009, .098)):
        c = np.stack([0 * a, 1.715 + dy - .020 * (.5 + .5 * np.cos(a)) * -1 * (dy < .095) - .014 - .024 * (.5 - .5 * np.cos(a)) * (dy < .095), 0 * a + .040], 1)
        d = np.stack([np.sin(a), 0 * a, np.cos(a)], 1)
        r, _, _ = cast(V, t, V, np.zeros((len(V), 1)), c, d, .2)
        r = np.where(np.isnan(r), np.nanmean(r), r)
        rows.append(c + d * (r + lift)[:, None])
        uv.append(dy)
    l, c0 = rows[-1], rows[-1].mean(0)
    for y in range(1, 10):
        v = y / 9
        c = c0 + [.030 * v * v, .072 * np.sin(v * 1.5), -.055 * v * v]
        rows.append(c + (l - c0) * max(.12, np.cos(v * 1.42)))
        uv.append(.10 + v * .1)
    P = np.concatenate(rows)
    f = [[r * C + c, r * C + (c + 1) % C, (r + 1) * C + (c + 1) % C, (r + 1) * C + c] for r in range(len(rows) - 1) for c in range(C)]
    t = np.array([x for q in f for x in ([q[0], q[1], q[2]], [q[0], q[2], q[3]])])
    W = np.zeros((len(P), 20))
    W[:, 3] = 1
    from common import normals
    cap = {'name': 'hat', 'P': P, 'N': normals(P, t), 'uv': np.stack([0 * P[:, 0], np.repeat(uv, C)], 1), 'W': W, 'tri': t}
    c1 = rows[-1].mean(0) + [.004, .008, -.006]
    y, x = np.mgrid[0:9, 0:16]
    e, a = (y / 8 - .5) * np.pi, x / 16 * 2 * np.pi
    n = np.stack([np.cos(e) * np.sin(a), np.sin(e), np.cos(e) * np.cos(a)], -1).reshape(-1, 3)
    f = [[r * 16 + c, r * 16 + (c + 1) % 16, (r + 1) * 16 + (c + 1) % 16, (r + 1) * 16 + c] for r in range(8) for c in range(16)]
    t = np.array([x for q in f for x in ([q[0], q[1], q[2]], [q[0], q[2], q[3]])])
    W = np.zeros((len(n), 20))
    W[:, 3] = 1
    return [cap, {'name': 'ball', 'P': c1 + n * .024, 'N': n, 'uv': n[:, :2] * 0, 'W': W, 'tri': t}]


def main(path):
    g = glb.load(path)
    if FRONT_ and len(sys.argv) > 2:                              # her face from two pictures in one piece each
        import head
        head.main(g, sys.argv[2] + '/front.rgb', sys.argv[2] + '/side.rgb')
    if FEMALE:
        rounder(g)
        for p in g['parts']:
            hers(p, BUN)
        for p in g['parts']:                                      # (a point on a seam of the unwrap is there twice)
            q, same = np.unique(p['P'].round(5), axis=0, return_inverse=True)
            same = same.ravel()
            t = same[p['tri']]
            p['N'] = normals(q, t)[same]
    WHO = '' if PLAYER == 1 else str(PLAYER)
    # the paint: the kit's colours come off, its folds and seams stay
    paint = g['paint'].astype(np.float32)
    S = paint.shape[0]
    for p in g['parts']:
        if p['name'] in ('jersey', 'shorts'):
            q = p['uv'] * S
            x0, y0 = np.maximum(np.floor(q.min(0)).astype(int) - 6, 0)
            x1, y1 = np.ceil(q.max(0)).astype(int) + 6
            a = paint[y0:y1, x0:x1]
            light = np.clip((a[..., 0] / np.maximum(a[..., 1], 1) - .55) / .3, 0, 1)
            flat = np.clip((bake.blur(light, 3) - .5) * 1.6 + .5, 0, 1)   # its edge without steps
            l = np.where(light > .5, a.mean(-1) / 222, a.mean(-1) / 74)
            near = np.clip(4 * bake.blur((light > .5).astype(np.float32), 3) * (1 - bake.blur((light > .5).astype(np.float32), 3)), 0, 1)
            l = l + (np.minimum(l, 1) * .15 + .85 - l) * near             # a clean edge where the two colours meet
            soft = bake.blur(np.clip(l, .3, 1.8), 5)
            lean = np.roll(soft, 9, 1) - np.roll(soft, -9, 1)
            paint[y0:y1, x0:x1] = np.stack([l * 128, flat * 255, np.clip(128 + lean * 420, 0, 255)], -1)
    calm(g)
    before = sum(len(p['tri']) for p in g['parts'])
    hidden(g)
    if LONG:
        g['paint'] = paint
        g['parts'] += curtain(g, cast, *LONG)
    small = halves(paint, 2)
    from PIL import Image
    Image.fromarray(np.clip(small + .5, 0, 255).astype(np.uint8)).save(OUT + f'player{WHO}-paint.jpg', quality=92, subsampling=0, optimize=True)
    parts = g['parts'] + hat(g)
    # two strips: what he always wears, and the cap
    data, order, o = [], [], 0
    for p in parts:
        s = strip(p['tri'])
        if order:
            order += [order[-1], s[0] + o]
        order += [i + o for i in s]
        data.append((p, MAT[p['name']]))
        o += len(p['P'])
    n = len(order) + len(order) % 2
    order += [order[-1]] * (n - len(order))
    print('triangles', before, '->', sum(len(p['tri']) for p in parts), 'points', o, 'strip', n)
    if n > 65534 or o > 65535:
        raise SystemExit('too long for one strip')
    # rows of 512: first the points, seven rows of dots for each of theirs, then the order
    wide = 512
    R = -(-o // wide)
    Q = -(-n // wide)
    px = np.zeros((R * 7 + Q, wide, 3), np.uint8)
    at = 0
    planes = np.zeros((7, R * wide, 3), np.uint8)
    for p, m in data:
        k = slice(at, at + len(p['P']))
        s = np.round(np.clip((p['P'] - LO) / SPAN, 0, 1) * 65535).astype(int)
        planes[0, k], planes[1, k] = s >> 8, s & 255
        j = np.argsort(-p['W'], 1, kind='stable')[:, :3]
        w = np.take_along_axis(p['W'], j, 1)
        w = w / w.sum(1, keepdims=True)
        planes[2, k] = j * 10
        planes[3, k] = np.c_[np.round(w[:, :2] * 255), np.full(len(j), m * 10)]
        c = np.round((unit(p['N']) * .5 + .5) * 65535).astype(int)
        planes[4, k] = c >> 8
        u = np.round(np.clip((p['uv'] + .5) / 4, 0, 1) * 65535).astype(int)
        planes[5, k] = np.stack([u[:, 0] >> 8, u[:, 0] & 255, u[:, 1] >> 8], 1)
        planes[6, k] = np.stack([u[:, 1] & 255, c[:, 0] & 255, c[:, 1] & 255], 1)
        at += len(p['P'])
    px[:R * 7] = planes.reshape(R * 7, wide, 3)
    i = np.zeros(Q * wide, int)
    i[:n] = order
    px[R * 7:] = np.stack([i >> 8, i & 255, 0 * i], -1).reshape(Q, wide, 3)
    write(OUT + f'player{WHO}.png', px)
    print('rows', R, 'GridMesh', f'Qt.size(1, {n // 2 - 1})', 'bytes', os.path.getsize(OUT + f'player{WHO}.png'))


if __name__ == '__main__':
    main(sys.argv[1])
