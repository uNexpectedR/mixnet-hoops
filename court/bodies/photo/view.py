"""Draws a mesh from a side without a window: for checking the model by itself."""
import numpy as np

from common import *


def raster(P2, z, tri, h, w):
    """nearest triangle at each dot, and where on it. P2: dots, z: smaller is nearer"""
    depth = np.full((h, w), np.inf)
    who = -np.ones((h, w), int)
    bar = np.zeros((h, w, 3), np.float32)
    a, b, c = P2[tri[:, 0]], P2[tri[:, 1]], P2[tri[:, 2]]
    det = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0])
    lo = np.floor(np.minimum(np.minimum(a, b), c)).astype(int)
    hi = np.ceil(np.maximum(np.maximum(a, b), c)).astype(int)
    lo, hi = np.maximum(lo, 0), np.minimum(hi, [w - 1, h - 1])
    size = hi - lo + 1
    ok = (np.abs(det) > 1e-9) & (size > 0).all(1)
    # triangles of like size together
    for S in (2, 3, 4, 6, 9, 14, 24, 48, 120, 400):
        k = np.where(ok & (size.max(1) <= S))[0]
        ok[k] = False
        for at in range(0, len(k), max(1, 400000 // (S * S))):
            i = k[at:at + max(1, 400000 // (S * S))]
            gy, gx = np.mgrid[0:S, 0:S]
            X = lo[i, 0, None, None] + gx
            Y = lo[i, 1, None, None] + gy
            d = det[i, None, None]
            px, py = X - a[i, 0, None, None], Y - a[i, 1, None, None]
            u = (px * (c[i, 1] - a[i, 1])[:, None, None] - py * (c[i, 0] - a[i, 0])[:, None, None]) / d
            v = (py * (b[i, 0] - a[i, 0])[:, None, None] - px * (b[i, 1] - a[i, 1])[:, None, None]) / d
            q = (u >= -1e-6) & (v >= -1e-6) & (u + v <= 1 + 1e-6) & (X < w) & (Y < h)
            n, yy, xx = np.where(q)
            if not len(n):
                continue
            u, v = u[n, yy, xx], v[n, yy, xx]
            X, Y = X[n, yy, xx], Y[n, yy, xx]
            t = i[n]
            D = z[tri[t, 0]] * (1 - u - v) + z[tri[t, 1]] * u + z[tri[t, 2]] * v
            o = np.argsort(-D, kind='stable')
            X, Y, D, t, u, v = X[o], Y[o], D[o], t[o], u[o], v[o]
            g = D < depth[Y, X]
            X, Y, D, t, u, v = X[g], Y[g], D[g], t[g], u[g], v[g]
            depth[Y, X] = D
            who[Y, X] = t
            bar[Y, X] = np.stack([1 - u - v, u, v], 1)
            # the last write wins and is the nearest: they were sorted
    return depth, who, bar


def look(P, tri, N, color, angle, box=(-.5, .5, -.03, 1.9), scale=500, sharp=2, shade=True, tex=None, uv=None):
    """from `angle` degrees around him (0 in front, 90 from his left); color: per vertex, or a picture with uv"""
    a = np.radians(angle)
    right = np.array([-np.cos(a), 0, -np.sin(a)])
    to = np.array([-np.sin(a), 0, np.cos(a)])
    k = scale * sharp
    x0, x1, y0, y1 = box
    q = np.stack([(P @ right - x0) * k, (y1 - P[:, 1]) * k], 1)
    h, w = int((y1 - y0) * k), int((x1 - x0) * k)
    d, who, bar = raster(q, -(P @ to), tri, h, w)
    out = np.full((h, w, 3), 224., np.float32)
    m = who >= 0
    t = tri[who[m]]
    B = bar[m]
    n = unit((N[t] * B[..., None]).sum(1))
    n = np.where((n @ to)[:, None] < 0, -n, n)
    if tex is not None:
        u = (uv[t] * B[..., None]).sum(1)
        H, W_ = tex.shape[:2]
        c = tex[np.clip((u[:, 1] * H).astype(int), 0, H - 1), np.clip((u[:, 0] * W_).astype(int), 0, W_ - 1), :3].astype(float)
    else:
        c = (color[t] * B[..., None]).sum(1)
    if shade:
        l = .50 + .30 * np.clip(n @ to, 0, 1) + .30 * np.clip(n @ unit(np.array([.35, .8, .45]) @ np.eye(3)), 0, 1)
        c = c * np.minimum(l, 1.1)[:, None]
    out[m] = c
    if sharp > 1:
        h2, w2 = h // sharp, w // sharp
        out = out[:h2 * sharp, :w2 * sharp].reshape(h2, sharp, w2, sharp, 3).mean((1, 3))
    return out
