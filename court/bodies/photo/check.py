"""check.py <player-1.glb> <out.png>: reads the model back by itself: counts, open edges, weights; and draws it from eight
sides, and with each joint bent, without the game"""
import sys

import numpy as np

import glb
from common import *
from view import look


def turn(axis, a):
    x, y, z = unit(np.array(axis, float))
    c, s = np.cos(a), np.sin(a)
    K = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
    return np.eye(3) + s * K + (1 - c) * K @ K


def bent(P, W, at, axis, a, bones):
    w = W[:, bones].sum(1, keepdims=True)
    return P + w * ((P - at) @ turn(axis, a).T + at - P)


def main(path, out):
    g = glb.load(path)
    P, T, U, W, o, total = [], [], [], [], 0, 0
    for p in g['parts']:
        q, same = np.unique(p['P'].round(5), axis=0, return_inverse=True)
        t = same.ravel()[p['tri']]
        t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]
        e = np.sort(np.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]]), 1)
        _, n = np.unique(e, axis=0, return_counts=True)
        s = p['W'].sum(1)
        print(f"{p['name']:7} triangles {len(p['tri']):6} points {len(p['P']):6} open edges {(n == 1).sum():4} edges of more than two {(n > 2).sum():3} "
              f"weights {s.min():.3f}-{s.max():.3f} bones a point {(p['W'] > 0).sum(1).max()} bad numbers {int((~np.isfinite(p['P'])).sum())}")
        total += len(p['tri'])
        P.append(p['P']); T.append(p['tri'] + o); U.append(p['uv']); W.append(p['W'])
        o += len(p['P'])
    P, T, U, W = map(np.concatenate, (P, T, U, W))
    print('all    ', total, 'paint', g['paint'].shape, 'height', round(P[:, 1].max() - P[:, 1].min(), 3))
    draw = lambda P, a: look(P, T, normals(P, T), None, a, box=(-.6, .6, -.05, 2.15), scale=250, sharp=2, tex=g['paint'], uv=U)
    top = np.concatenate([draw(P, a) for a in range(0, 360, 45)], 1)
    # right side: shoulder up in front, shoulder out, elbow, wrist, hip, knee, ankle, neck
    arm, leg = [7, 9, 11, 13], [15, 17, 19]
    B = [((.196, 1.472, -.018), (1, 0, 0), -2.4, arm), ((.196, 1.472, -.018), (0, 0, 1), 1.5, arm), ((.240, 1.165, -.03), (1, 0, 0), -1.9, arm[1:]),
         ((.263, .905, .062), (0, 0, 1), .8, arm[3:]), ((.1, .98, 0), (1, 0, 0), -1.4, leg), ((.118, .516, .01), (1, 0, 0), 1.5, leg[1:]),
         ((.146, .085, -.048), (1, 0, 0), .5, leg[2:]), ((0, 1.55, 0), (0, 1, 0), .8, [3])]
    low = np.concatenate([draw(bent(P, W, np.array(a), x, r, b), -40) for a, x, r, b in B], 1)
    write(out, np.concatenate([top, low]))


if __name__ == '__main__':
    main(*sys.argv[1:3])
