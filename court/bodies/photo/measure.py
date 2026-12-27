"""measure.py <work folder> <player-1.glb> <out.png>: his outline beside the pictures', height by height, in mm from the middle;
and him in plain grey, without paint, to see the surface itself"""
import sys

import numpy as np

import glb
from common import *
from view import look, raster


def main(work, path, out):
    g = glb.load(path)
    A = picture(work + '/body.rgb')
    P = np.concatenate([p['P'] for p in g['parts']])
    o = np.cumsum([0] + [len(p['P']) for p in g['parts']])
    T = np.concatenate([p['tri'] + i for p, i in zip(g['parts'], o)])
    kit = np.concatenate([np.full(len(p['tri']), p['name'] == 'jersey') for p in g['parts']])
    bg = np.median(A[60:200, :20].reshape(-1, 3), 0)
    bad = {}
    for v, name in enumerate(('front', 'his left', 'back', 'his right')):
        q = spot(P, v)
        q[:, 0] -= 500 * v
        d, who, _ = raster(q, -(P @ LOOK[v]), T, 1125, 500)
        his = who >= 0
        pic = np.abs(A[:, v * 500:v * 500 + 500].astype(float) - bg).max(-1) > 34
        print(name, '| mm above the floor: left edge, right edge (his - picture, mm), width %')
        for y in range(64, 500, 12):
            a, b = runs(pic[y], 6), runs(his[y], 1)
            if not a or not b:
                continue
            l, r = b[0][0] - a[0][0], b[-1][1] - a[-1][1]
            w = 100 * ((b[-1][1] - b[0][0]) / (a[-1][1] - a[0][0]) - 1)
            print(f'   {(FLOOR - y) / SCALE * 1000:5.0f}: {l / SCALE * 1000:+5.0f} {r / SCALE * 1000:+5.0f}  {w:+4.0f}%' + (' <--' if abs(w) > 5 else ''))
            bad[name] = bad.get(name, 0) + (abs(w) > 5)
    print('rows over 5%:', bad)
    N = np.concatenate([p['N'] for p in g['parts']])
    grey = np.full((len(P), 3), 190.)
    write(out, np.concatenate([look(P, T, N, grey, a, box=(-.33, .33, 1.02, 1.87), scale=750, sharp=2) for a in (0, 40, 90, 180)], 1))


if __name__ == '__main__':
    main(*sys.argv[1:4])
