"""What the other scripts here share: pictures in and out, the bones, rays against a mesh, and the measured views."""
import json
import struct
import zlib

import numpy as np

from man import *

VIEWS = ((0, -1), (2, -1), (0, 1), (2, 1))   # which way across a view goes: axis, sign
LOOK = np.array([[0, 0, 1], [-1, 0, 0], [0, 0, -1], [1, 0, 0]], float)   # from where it is looked at


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def smooth(a, b, x):
    t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return a + (b - a) * t


def picture(path):
    return np.fromfile(path, np.uint8).reshape(1125, 2000, 3).astype(np.float32)


def write(path, a):
    a = np.clip(np.asarray(a) + (0 if a.dtype == np.uint8 else .5), 0, 255).astype(np.uint8)
    h, w, c = a.shape
    d = a.astype(np.int16).copy()
    d[:, 1:] -= a[:, :-1]
    up = a.astype(np.int16).copy()
    up[1:] -= a[:-1]
    d, up = d.astype(np.uint8), up.astype(np.uint8)
    cost = lambda q: np.abs(q.astype(np.int8).astype(int)).sum((1, 2))
    pick = cost(up) < cost(d)
    raw = np.where(pick[:, None], up.reshape(h, -1), d.reshape(h, -1))
    raw = np.c_[np.where(pick, 2, 1).astype(np.uint8), raw].tobytes()
    part = lambda t, q: struct.pack('>I', len(q)) + t + q + struct.pack('>I', zlib.crc32(t + q))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, {3: 2, 4: 6}[c], 0, 0, 0)) +
                part(b'IDAT', zlib.compress(raw, 9)) + part(b'IEND', b''))


# ---- the bones: 0 hips, 1 chest, 2 neck, 3 head, then left and right: 4 shoulder, 6 upper arm, 8 and 10 forearm,
# 12 hand, 14 thigh, 16 shin, 18 foot. A frame is (place, matrix with the directions as columns, length)
def frame(o, y, h):
    y = unit(np.asarray(y, float))
    x = unit(np.cross(y, h))
    return np.asarray(o, float), np.stack([x, y, np.cross(x, y)], 1), 1.0


def bones(j, palm):
    I = np.eye(3)
    B = [(j['pel'], I, np.linalg.norm(j['che'] - j['pel'])), (j['che'], I, 1.0), None, (j['hea'], I, 1.0)] + [None] * 16
    up = unit(j['hea'] - j['che'])
    x = unit(np.array([1., 0, 0]) - up * up[0])
    B[2] = (j['che'], np.stack([x, up, np.cross(x, up)], 1), np.linalg.norm(j['hea'] - j['che']))
    for i, n in enumerate('LR'):
        s = -1 if i == 0 else 1
        S, E, A, D, H, K, F = (j[c + n] for c in 'seadhkf')
        h = E - (S + A) / 2
        o, m, _ = frame(S, E - S, h)
        B[6 + i] = (o, m, np.linalg.norm(E - S))
        B[4 + i] = (o, m, 1.0)
        o, m, _ = frame(E, A - E, h)
        B[8 + i] = B[10 + i] = (o, m, np.linalg.norm(A - E))
        B[12 + i] = frame(A, D, np.array([palm[0] * s, palm[1], palm[2]]))
        k = K - (H + F) / 2
        o, m, _ = frame(H, K - H, k)
        B[14 + i] = (o, m, np.linalg.norm(K - H))
        o, m, _ = frame(K, F - K, k)
        B[16 + i] = (o, m, np.linalg.norm(F - K))
        B[18 + i] = (F, I, 1.0)
    return B


def carry(p, w, A, B):
    """points p with weights w, from the pose of A to that of B"""
    out = np.zeros_like(p)
    for b in range(20):
        i = np.where(w[:, b] > 0)[0]
        if len(i):
            q = (p[i] - A[b][0]) @ A[b][1]
            q[:, 1] *= B[b][2] / A[b][2]
            out[i] += (B[b][0] + q @ B[b][1].T) * w[i, b:b + 1]
    return out


# how he stands in the pictures: folk.vert has the same numbers
def stance():
    j = {'pel': [0, .98, 0], 'che': [0, 1.41, 0], 'hea': [0, 1.715, .03]}
    for n, s in (('L', -1), ('R', 1)):
        j['s' + n] = [.196 * s, 1.472, -.018]
        j['e' + n] = [.240 * s, 1.165, -.030]
        j['a' + n] = [.263 * s, .905, .062]
        j['d' + n] = unit(np.array([-.13 * s, -.95, .23]))
        j['h' + n] = [.100 * s, .980, 0]
        j['k' + n] = [.118 * s, .516, .010]
        j['f' + n] = [.146 * s, .085, -.048]
    return {k: np.array(v, float) for k, v in j.items()}


PALM = np.array([-1.0, -.15, -.25])   # which way his right hand looks in the pictures


def cast(P, tri, N, W, o, d, far, first=False, chunk=64):
    """rays o + d r against the triangles: how far (nan: nothing), the normal and the weights there"""
    a = P[tri[:, 0]]
    e, f = P[tri[:, 1]] - a, P[tri[:, 2]] - a
    n = len(o)
    R = np.full(n, np.nan)
    M, Q = np.zeros((n, 3)), np.zeros((n, W.shape[1]))
    for i in range(0, n, chunk):
        O, D = o[i:i + chunk], d[i:i + chunk]
        h = np.cross(D[:, None], f[None])
        det = (e[None] * h).sum(2)
        det = np.where(np.abs(det) < 1e-13, np.nan, det)
        s = O[:, None] - a[None]
        u = (s * h).sum(2) / det
        q = np.cross(s, e[None])
        v = (D[:, None] * q).sum(2) / det
        r = (f[None] * q).sum(2) / det
        with np.errstate(invalid='ignore'):
            ok = (u > -1e-4) & (v > -1e-4) & (u + v < 1.0001) & (r > .001) & (r < far)
        r = np.where(ok, r, np.inf if first else -np.inf)
        k = r.argmin(1) if first else r.argmax(1)
        g = np.arange(len(O))
        good = np.isfinite(r[g, k])
        t = tri[k]
        w = np.stack([1 - u[g, k] - v[g, k], u[g, k], v[g, k]], 1)
        w = np.nan_to_num(w)
        R[i:i + chunk] = np.where(good, r[g, k], np.nan)
        M[i:i + chunk] = unit((N[t] * w[..., None]).sum(1))
        Q[i:i + chunk] = (W[t] * w[..., None]).sum(1)
    return R, M, Q


OURS = {'spine04': ((0, .65), (1, .35)), 'spine03': ((0, .3), (1, .7)), 'neck01': ((1, .45), (2, .55))}


def ours(b):
    side = 0 if b.endswith('.L') else 1
    n = b.rsplit('.', 1)[0] if b[-2:] in ('.L', '.R') else b
    if n in OURS:
        return OURS[n]
    for start, to in (('root', 0), ('spine05', 0), ('pelvis', 0), ('spine0', 1), ('breast', 1), ('clavicle', 1), ('neck', 2),
                      ('shoulder01', 4), ('upperarm02', 6), ('lowerarm01', 8), ('lowerarm02', 10), ('wrist', 12),
                      ('finger', 12), ('metacarpal', 12), ('upperleg', 14), ('lowerleg', 16), ('foot', 18), ('toe', 18)):
        if n.startswith(start):
            return ((to + (side if to > 3 else 0), 1),)
    if n == 'upperarm01':
        return ((4 + side, .4), (6 + side, .6))
    return ((3, 1),)


def base(path):
    """MakeHuman's body in our metres, standing as he does in the pictures"""
    d = json.load(open(path))
    p, tri = np.array(d['points']), np.array(d['tri'])[:, [0, 2, 1, 3]]   # (x is turned round, so the faces are)
    w, fin = np.zeros((len(p), 20)), np.zeros((len(p), 11))
    joints = np.zeros((len(p), 2, 5, 3))                          # side, finger, joint
    for b, l in d['weights'].items():
        for i, k in l:
            if i < len(p):
                for o, q in ours(b):
                    w[i, o] += k * q
                if b.startswith('finger'):
                    fin[i, (0 if b.endswith('L') else 5) + int(b[6])] += k
                    joints[i, 0 if b.endswith('L') else 1, int(b[6]) - 1, int(b[8]) - 1] += k
    s = w.sum(1)
    w[s == 0, 3] = 1
    w /= w.sum(1, keepdims=True)
    e = np.unique(tri[tri[:, 3] == 1, :3])
    w[e] = 0
    w[e, 3] = 1
    J = d['joints']
    hip, ank = J['upperleg01.R'][0], J['foot.R'][0]
    k = (.98 - .085) / (hip[1] - ank[1])
    S = lambda q: np.stack([np.asarray(q)[..., 0] * k, (np.asarray(q)[..., 1] - hip[1]) * k + .98, (np.asarray(q)[..., 2] - hip[2]) * k], -1)
    at = lambda b, end=0: S(J[b][end])
    M, R = {'pel': np.array([0, .98, 0])}, stance()
    M['che'] = np.array([0, at('upperarm01.R')[1] - .07, at('upperarm01.R')[2]])
    for n in 'LR':
        for c, b in (('s', 'upperarm01.'), ('e', 'lowerarm01.'), ('a', 'wrist.'), ('h', 'upperleg01.'), ('k', 'lowerleg01.'), ('f', 'foot.')):
            M[c + n] = at(b + n)
        M['d' + n] = unit(at('finger3-1.' + n) - M['a' + n])
    eye = at('eye.R')
    M['hea'] = np.array([0, eye[1] - .004, eye[2] - .095])
    a = at('finger2-1.R') - at('finger5-1.R')
    palm = unit(np.cross(a, M['dR']))
    if np.dot(at('finger3-3.R', 1) - at('finger3-1.R'), palm) < 0:
        palm = -palm
    A, B = bones(M, palm), bones(R, PALM)
    P = carry(S(p), w, A, B)
    to = lambda b, end, bone: carry(S(J[b][end])[None], np.eye(20)[[bone]], A, B)[0]
    return {'P': P, 'tri': tri[:, :3], 'eye': tri[:, 3] == 1, 'W': w, 'F': fin, 'J': joints, 'joint': to, 'B': B, 'R': R, 'names': list(J)}


def normals(P, tri):
    n = np.cross(P[tri[:, 1]] - P[tri[:, 0]], P[tri[:, 2]] - P[tri[:, 0]])
    o = np.zeros_like(P)
    for c in range(3):
        np.add.at(o, tri[:, c], n)
    return unit(o)


def runs(m, least=3):
    d = np.diff(np.r_[0, m.astype(int), 0])
    return [(int(s), int(e)) for s, e in zip(np.where(d == 1)[0], np.where(d == -1)[0]) if e - s >= least]


def spot(p, view):
    """where points are in a view of body.rgb, in dots"""
    ax, s = VIEWS[view]
    return np.stack([view * 500 + MID[view] + s * p[..., ax] * SCALE, FLOOR - p[..., 1] * SCALE], -1)
