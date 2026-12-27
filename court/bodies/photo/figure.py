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
    wide = np.interp(y, [.55, .95, 1.03, 1.14, 1.30, 1.44, 1.53, 1.58, 1.61, 1.64], [.97, 1.03, 1.01, .88, .90, .92, .91, .85, .90, .98])
    deep = np.interp(y, [.55, .95, 1.03, 1.14, 1.30, 1.44, 1.53, 1.58, 1.61, 1.64], [.98, 1.0, .97, .88, .90, .90, .90, .88, .92, .97])
    x = P[:, 0] * wide
    z = P[:, 2] * deep
    a = np.abs(x)
    front = smooth(.01, .05, z)
    z = z + .024 * front * np.exp(-((a - .064) / .050) ** 2 - np.where(y > 1.315, ((y - 1.315) / .070) ** 2, ((y - 1.315) / .055) ** 2))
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
        P[:, 2] -= .036 * np.sqrt(np.clip(1 - r ** 2, 0, 1)) * smooth(-.02, -.05, P[:, 2])
    p['P'] = P.astype(np.float32)
