"""player.py <work folder> <MakeHuman's base.obj> <player-1.glb>: from the pictures (body.rgb and head.rgb in the work folder: 2000 x 1125, four
views each) and MakeHuman's body (base.json, from base.mjs) to a model with a skeleton. See ../README.md"""
import os
import sys
import time

import numpy as np

import bake
import glb
import kit
from common import *
from skin import even, fit, hands, headspot, outlines, skinny
from view import look


def unwrap(path):
    vt, F, g = [], [], ''
    for l in open(path):
        if l.startswith('vt '):
            vt.append([float(x) for x in l.split()[1:3]])
        elif l.startswith('g '):
            g = l[2:].strip()
        elif l.startswith('f ') and g in ('body', 'helper-l-eye', 'helper-r-eye'):
            F.append([[int(q) - 1 for q in x.split('/')[:2]] for x in l.split()[:0:-1]] + [g != 'body'])
    return np.array(vt), F


def triangles(faces):
    return np.array([x for f in faces for x in ([f[:3]] if len(f) == 3 else [[f[0], f[1], f[2]], [f[0], f[2], f[3]]])])


def near(p, line):
    """how far points are from a line"""
    o = np.full(len(p), 9., np.float32)
    for a, b in zip(line[:-1], line[1:]):
        d = b - a
        k = np.where(np.abs(p - (a + b) / 2).max(1) < .06)[0]
        t = np.clip((p[k] - a) @ d / max(d @ d, 1e-12), 0, 1)
        o[k] = np.minimum(o[k], np.linalg.norm(p[k] - a - t[:, None] * d, axis=1))
    return o


def main(work, obj):
    t0 = time.time()
    say = lambda *a: print(f'{time.time() - t0:5.1f} s', *a, flush=True)
    A, H = picture(work + '/body.rgb'), picture(work + '/head.rgb')
    b = fit(base(work + '/base.json'), outlines(A, H))
    if os.path.exists(work + '/headfill.rgb'):                    # the head's pictures with their edges carried on outwards
        H = picture(work + '/headfill.rgb')
    hands(b)
    P = b['P']                                                    # the mouth where the pictures have it
    P[:, 1] -= MOUTH * np.exp(-((P[:, 1] - 1.6485) / .016) ** 2) * smooth(.075, .11, P[:, 2]) * smooth(.055, .035, np.abs(P[:, 0]))
    b['N'] = normals(P, b['tri'])
    out = kit.measured(A)
    kit.inside(b, out)
    say('body')
    M = {'shirt': kit.shirt(b, out, H), 'shorts': kit.shorts(b, out), 'shoer': kit.shoe(1), 'shoel': kit.shoe(-1),
         'sockr': kit.sock(b, 1), 'sockl': kit.sock(b, -1)}
    kit.close(b, M['shirt'])
    for m in M.values():
        m['tri'] = triangles(m['faces'])
        m['N'] = normals(m['P'], m['tri'])
    say('kit')
    # the skin with its unwrap: a point for each place in the picture
    vt, F = unwrap(obj)
    rects = list(bake.SKIN.items())
    of = lambda f: next(k for k, ((x0, y0, x1, y1), _) in rects if x0 <= f[0] <= x1 and y0 <= f[1] <= y1)
    key, vid, uv, part, faces = {}, [], [], [], []
    for f in F:
        c = vt[[q[1] for q in f[:-1]]].mean(0)
        n = of(c)
        (x0, y0, x1, y1), r = bake.SKIN[n]
        o = []
        for v, t in f[:-1]:
            k = (v, t, n)
            if k not in key:
                key[k] = len(vid)
                vid.append(v)
                uv.append([r[0] + (vt[t][0] - x0) / (x1 - x0) * r[2], r[1] + (y1 - vt[t][1]) / (y1 - y0) * r[3]])
            o.append(key[k])
        faces.append(o)
        part.append((n, f[-1]))
    vid = np.array(vid)
    S = {'P': b['P'][vid], 'N': b['N'][vid], 'W': b['W'][vid], 'dots': np.array(uv), 'faces': faces, 'part': part, 'vid': vid}
    S['tri'] = triangles(faces)
    tp = np.array([p for f, p in zip(faces, part) for _ in range(len(f) - 2)], dtype=object)
    S['tp'] = tp[:, 0].astype(str)
    S['eye'] = tp[:, 1].astype(bool)
    everything = [(S['P'], S['tri'])] + [(m['P'], m['tri']) for m in M.values()]
    o, SP, ST = 0, [], []
    for p, t in everything:
        SP.append(p)
        ST.append(t + o)
        o += len(p)
    paint = bake.Paint((np.concatenate(SP), np.concatenate(ST)), (S['P'], S['tri']), A, H)
    if os.path.exists(work + '/hair.gray'):
        paint.hair = np.fromfile(work + '/hair.gray', np.uint8).reshape(1125, 2000).astype(np.float32) / 255
    strands = picture(work + '/hairfill.rgb') if HAIRLINE is not None else None
    say('views')
    tex = np.zeros((bake.SIZE, bake.SIZE, 3), np.float32)
    known = np.zeros((bake.SIZE, bake.SIZE), np.float32)
    edge = np.ones((bake.SIZE, bake.SIZE), np.float32)                # how far from the clothes' edges

    def put(rect, m, c, w):
        x, y, wd, h = rect
        tex[y:y + h, x:x + wd][m] = c
        known[y:y + h, x:x + wd][m] = w
    keep = {}
    for n, (_, r) in bake.SKIN.items():
        t = S['tri'][(S['tp'] == n)]
        if not len(t) or n in ('mouth', 'feet'):
            continue
        m, p, d, on = bake.texels(S['dots'], (t, t), S['P'], S['N'], r)
        keep[n] = (r, m, p.astype(np.float32), d.astype(np.float32), on)
    skin_ = [n for n in keep if n not in ('eyes', 'lids')]
    size = [len(keep[n][2]) for n in skin_]
    p, d = (np.concatenate([keep[n][i] for n in skin_]) for i in (2, 3))
    on = [np.concatenate([keep[n][4][i] for n in skin_]) for i in (0, 1)]
    on[1] = on[1].astype(np.float32)
    mouth_ = smooth(.036, .030, np.abs(p[:, 0])) * smooth(.018, .013, np.abs(p[:, 1] - FEATURES[1] + .002)) * smooth(.07, .08, p[:, 2])
    col, all_ = np.zeros((len(p), 3), np.float32), np.zeros(len(p), np.float32)
    sure = np.zeros(len(p), np.float32)
    hair_ = np.zeros(len(p), np.float32)                          # how much of it is hair of a colour near the skin's
    # how much each point takes from the head's own pictures; what is not in them is the body's
    a = (smooth(1.475, 1.52, p[:, 1]) * smooth(.185, .145, np.abs(p[:, 0]))).astype(np.float32)
    brow = smooth(1.712, 1.722, p[:, 1]) * smooth(1.758, 1.748, p[:, 1])      # (to its very end)
    up = smooth(1.748, 1.764, p[:, 1])
    face = smooth(mix(.045, .025, brow), mix(.085, .050, brow), p[:, 2]) * smooth(1.56, 1.60, p[:, 1])
    face *= smooth(mix(.068, .054, up) + .016 * brow, mix(.050, .038, up) + .018 * brow, np.abs(p[:, 0]))
    face *= np.maximum(smooth(-.80, -.40, d[:, 1]), smooth(1.612, 1.622, p[:, 1]))                           # not what looks at the floor
    line = np.zeros(len(p), np.float32)
    if HAIRLINE is not None:                                      # one line round the head, whatever the pictures' views make of it
        wave = .0010 * np.sin(p[:, 2] * 900 + p[:, 0] * 700) + .0008 * np.sin(p[:, 0] * 1900 - p[:, 2] * 1300)
        fine = .0016 * np.sin(p[:, 2] * 4200 + np.sin(p[:, 1] * 900) * 2) * np.sin(p[:, 2] * 1700 + 1)      # single hairs
        wave = wave + fine
        line = smooth(-.0042, .0042, p[:, 1] + wave - np.interp(p[:, 2], *HAIRLINE.T)).astype(np.float32)
        arch = smooth(-.0030, .0030, p[:, 1] + wave - np.interp(np.abs(p[:, 0]), *ARCH.T)) * smooth(.044, .048, p[:, 2])
        arch *= smooth(-.0045, .0045, p[:, 1] + wave - np.interp(p[:, 2], [.044, .054, .064, .075, .087, .100, .115], [1.716, 1.721, 1.731, 1.746, 1.760, 1.772, 1.780]))   # it runs out towards the ear
        line = np.maximum(line, arch).astype(np.float32)
        line *= smooth(.95, 1.05, np.maximum(np.hypot((p[:, 2] - .028) / .027, (p[:, 1] - 1.697) / .035), (np.abs(p[:, 0]) < .072) * 2))   # an ear has none
    f = d.copy()
    if FACE:
        face = smooth(.060, .085, p[:, 2]) * smooth(1.56, 1.60, p[:, 1]) * smooth(.074, .046, np.abs(p[:, 0])) * (1 - line)
        face *= np.maximum(smooth(-.80, -.40, d[:, 1]), smooth(1.612, 1.622, p[:, 1]))
    kept = FACE * .8 * smooth(1.585, 1.615, p[:, 1])                # how much of the head's own light and shade stays
    f[:, 2] += face * (1.8 if FACE else .9)                                          # the face from in front, as far as that goes
    ear = (np.abs(p[:, 0]) > .060) & (np.abs(p[:, 1] - 1.700) < .040) & (np.abs(p[:, 2] - .026) < .030)
    f[ear] = np.sign(p[ear][:, :1]) * [[1, 0, 0]]                  # an ear from its side
    f = unit(f).astype(np.float32)
    front = None
    for headed in (False, True):
        for v in range(4):
            by = np.where((a > 0) & (p[:, 1] > 1.45) if headed else a < 1)[0]
            by = by[((f if headed else d)[by] @ LOOK[v]) > .10]
            q = (f if headed else d)[by]
            c, w = paint.views(p[by], q, 'skin', 4, headed, only=(v,))
            hers = np.zeros(len(by), np.float32) if not headed else line[by] if HAIRLINE is not None else paint.hairy(p[by], v)
            bare = w * skinny(c) * (c.mean(1) > 45) * (1 - mouth_[by]) * (1 - hers)
            c0 = c
            hold = np.maximum(mouth_[by], smooth(80, 45, c.mean(1))) if headed else None
            c = bake.evened(c, bare, (on[0][by], on[1][by]), vid, S['tri'], *EVEN[headed], TONE, hold)
            if headed:
                c = mix(c, c0, kept[by][:, None])
            if headed and v == 0:                                 # what this did beside the eyes is done to them, too
                k = (np.abs(np.abs(p[by][:, 0]) - EYE) < .02) & (np.abs(p[by][:, 1] - 1.700) < .006) & (bare > .4)
                front = np.median(c[k], 0) / np.median(c0[k], 0)
            share = np.maximum(q @ LOOK[v] - .10, 0) ** (3 if headed else 4) * w * (a[by] if headed else 1 - a[by])
            if headed and HAIRLINE is not None:                   # skin and hair come from pictures of their own
                paint.head, was = strands, paint.head
                c0 = paint.views(p[by], q, 'skin', 4, headed, only=(v,))[0]
                paint.head = was
            c = mix(c, c0, hers[:, None])
            hair_[by] += hers * share
            col[by] += c * share[:, None].astype(np.float32)
            all_[by] += share
            sure[by] = np.maximum(sure[by], w)
        say('head' if headed else 'body', 'pictures laid on')
    col /= np.maximum(all_, 1e-9)[:, None]
    hair_ /= np.maximum(all_, 1e-9)
    as_it_was = col.copy()
    sure = np.clip((sure * (all_ > 1e-6) - .15) / .45, 0, 1)
    # once more over all of it, so that head, arms and legs are one
    l = col.mean(1)
    hold = np.maximum(mouth_, smooth(80, 45, l) * (p[:, 1] > 1.55))
    col = mix(bake.evened(col, sure * (l > 60) * (1 - mouth_) * (1 - hair_), on, vid, S['tri'], 8, .7, TONE, hold), col, kept[:, None])
    l = col.mean(1)
    t_ = np.mean(TONE)
    body_ = p[:, 1] < 1.50                                        # nothing there much darker or lighter than the rest of him
    col *= np.where(body_, np.clip(l, t_ * .72, t_ * 1.16) / np.maximum(l, 1), 1)[:, None]
    l = col.mean(1)                                               # what still shines, less
    col *= np.where(l > t_ * 1.10, (np.maximum(l, 1) / (t_ * 1.10)) ** -.5, 1)[:, None]
    l = col.mean(1)
    hue = np.asarray(TONE) / t_                                   # and of one colour, but for the lips
    col = mix(col, l[:, None] * hue, (np.where(body_, .9, .45) * (1 - .6 * kept) * (1 - mouth_) * smooth(40, 80, l))[:, None])
    # shins, knees and elbows: small clouds of shade, too
    k = np.maximum(smooth(.80, .70, p[:, 1]), smooth(.170, .200, np.abs(p[:, 0])) * smooth(1.46, 1.40, p[:, 1]) * smooth(.93, .97, p[:, 1]))
    k = (k * sure).astype(np.float32)
    leg_ = bake.evened(col, k, on, vid, S['tri'], 2, .85, TONE)
    col = mix(col, leg_, k[:, None])
    col = col * mix(np.ones(3), np.array([.96, .99, .98]), mouth_[:, None])      # lips a little less red
    # below the neck nothing is hair: there what is dark over a hand's width is shade as well, and `evened` leaves it
    k = (smooth(1.52, 1.47, p[:, 1]) * sure).astype(np.float32)
    flat_ = bake.flatter(col, k, on, vid, S['tri'], 2, .85)
    l = flat_.mean(1)
    flat_ *= (np.clip(l, t_ * .86, t_ * 1.10) / np.maximum(l, 1))[:, None]
    col = mix(col, flat_, k[:, None])
    # what no picture shows well is as the rest of him, not as the dark rim of what they do show
    k = smooth(1.55, 1.50, p[:, 1]) * (1 - smooth(.35, .90, sure))
    col = mix(col, np.asarray(TONE), k[:, None])
    sure = np.maximum(sure, k)
    # the shadow under the chin is the game's: half of it comes out
    l = np.maximum(col.mean(1), 1)
    k = smooth(1.612, 1.600, p[:, 1]) * smooth(1.550, 1.570, p[:, 1]) * smooth(-.01, .03, p[:, 2])
    col *= mix(1, np.maximum(1, (t_ * .80 / l) ** .5), k)[:, None]
    if FACE:                                                      # cheek bones catch the light, the hollow below them and the temple do not
        x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
        spot = lambda y0, z0, h, w: np.exp(-((y - y0 - (z - z0) * .25) / h) ** 2 - ((z - z0) / w) ** 2) * smooth(.030, .045, x)
        bone, hollow, temple = spot(1.690, .088, .010, .026), spot(1.662, .070, .012, .024), spot(1.742, .072, .016, .018)
        col *= (1 + .07 * bone - .09 * hollow - .05 * temple)[:, None]
        col *= mix(np.ones(3), np.array([1.03, .955, .955]), (.9 * spot(1.680, .098, .014, .020))[:, None])       # and a little colour
    col = mix(col, as_it_was, hair_[:, None]) * np.asarray(SHADE)
    del as_it_was
    hairs = {}
    at = 0
    lit = {}
    for n, l in zip(skin_, size):
        lit[n] = col[at:at + l]
        hairs[n] = hair_[at:at + l]
        keep[n] = keep[n][:2] + (None, None, None, sure[at:at + l], keep[n][4])
        at += l
    del p, d, f, col, all_
    for n in [n for n in keep if n in ('eyes', 'lids')]:
        r, m, p, d, _ = keep.pop(n)
        c, w = paint.views(p, d, 'any', 1, True, only=(0,))
        c, w = c * front * np.asarray(SHADE), w * (d[:, 2] > .35)
        if n == 'eyes':
            c, w = bake.eyeball(p, (208, 193, 186)), np.ones(len(p))
        put(r, m, c, w)
    q = [keep[n][:2] for n in keep]
    c = bake.spread(np.concatenate([lit[n] for n in keep]), np.concatenate([keep[n][5] for n in keep]),
                    [np.concatenate([keep[n][6][i] for n in keep]) for i in (0, 1)], vid, S['tri'])
    at = 0
    for r, m in q:
        l = m.sum()
        put(r, m, c[at:at + l], np.ones(l))
        at += l
    x, y, wd, h = keep['head'][0]
    HAIR = np.zeros((bake.SIZE, bake.SIZE), np.float32)
    HAIR[y:y + h, x:x + wd][keep['head'][1]] = hairs['head']
    say('skin')
    insides = []
    for n, r in bake.KIT.items():
        m = M[n]
        m['dots'] = bake.place(m['uv'], r)
        t = m['tri']
        # a tube's last column meets its first across the edge of its place
        d_ = m['dots'].copy()
        w_ = (d_[t][:, :, 0].max(1) - d_[t][:, :, 0].min(1)) > r[2] * (.35 if n == 'shorts' else .5)
        m['wrap'] = w_
        full = r[2] - 3
        if n == 'shorts':
            full = full / 2
        P, N, D, T = m['P'], m['N'], d_, t.copy()
        extra = {}
        for i in np.where(w_)[0]:
            for j in range(3):
                v = t[i, j]
                lo = D[t[i], 0].min()
                if D[v, 0] - lo < r[2] * .2:
                    if v not in extra:
                        extra[v] = len(D) + len(extra)
                    T[i, j] = extra[v]
        if extra:
            e = np.array(list(extra))
            m['P'], m['N'], m['W'] = P[np.r_[0:len(P), e]], N[np.r_[0:len(P), e]], m['W'][np.r_[0:len(P), e]]
            m['dots'] = np.r_[D, D[e] + [full, 0]]
            m['same'] = np.r_[np.arange(len(P)), e]
        else:
            m['same'] = np.arange(len(P))
        m['tri'] = T
        q, p, d, on = bake.texels(m['dots'], (T, T), m['P'], m['N'], r)
        if n in ('shirt', 'shorts'):
            c, w = paint.views(p, d, 'kit', 3)
            if n == 'shorts':                                     # the shirt's own shadow and edge
                w = w * smooth(1.047, 1.038, p[:, 1])
            c, _ = bake.unlit(c, d, w, .85)
            c = bake.flatter(c, w, on, m['same'], T, 2 if n == 'shirt' else 8, .95)              # the folds stay, the clouds do not
            l = c.mean(1) / np.median(c[w > .5].mean(1))
            if n == 'shirt':                                      # its shine is the game's
                l = np.clip(l, .80, 1.08)
            c = np.repeat(l[:, None] * 128, 3, 1)
            if n == 'shirt':
                e = np.min([near(p, l) for l in b['shirtloops']], 0)
            else:
                e = np.minimum(np.where(np.abs(p[:, 0]) > .10, near(p * [0, 1, 1], b['vent'] * [0, 1, 1]), 1), p[:, 1] - .5725)
            c = bake.spread(c, w, on, m['same'], T)
            put(r, q, c, np.ones(len(c)))
            x, y, wd, h = r
            free = ~bake.widest(q.astype(np.float32), 22).astype(bool)    # a place nobody uses, for the cloth's inside
            free[:24] = free[-24:] = free[:, :24] = free[:, -24:] = False
            fy, fx = [int(i[len(i) // 2]) for i in np.where(free)]
            dark = (x + fx, y + fy)
            edge[y:y + h, x:x + wd][q] = e
        else:
            c, w = paint.views(p, d, 'white' if n[:4] == 'sock' else 'any', 6, mirror=True)
            c, _ = bake.unlit(c, d, w, .2)
            if n[:4] == 'shoe':
                gy, gx = np.where(q)
                c, w = kit.shoepaint(p, d, (gx - 1.5) / (r[2] - 3), 1 - (gy - 1.5) / (r[3] - 3)), np.ones(len(p))
            else:                                                 # clean and white, only the ribs
                c = bake.flatter(c, w, on, m['same'], T, 3, .95)
                l = c.mean(1)
                c = np.repeat(np.clip(l / np.median(l[w > .5]), .82, 1.07)[:, None], 3, 1) * [230, 230, 228]
            c = bake.spread(c, w, on, m['same'], T)
            put(r, q, c, np.ones(len(c)))
        if n in ('shirt', 'shorts'):
            kit.lined(m, (b['P'], b['tri']), dark, .030 if n == 'shirt' else .010)
            insides.append((dark, GREEN * .42 if n == 'shorts' else CREAM * .60))
    say('kit painted')
    # the pictures' own kit in the file: green, with light seams
    for n in ('shirt', 'shorts'):
        x, y, wd, h = bake.KIT[n]
        q, e = tex[y:y + h, x:x + wd], edge[y:y + h, x:x + wd]
        wide = .0172 if n == 'shirt' else .0182
        k = smooth(wide + .0004, wide - .0004, e)[..., None]
        line = 1 - .22 * np.exp(-((e - wide - .0006) / .0007) ** 2)[..., None]     # the stitch along the seam
        q[:] = mix(q / 128 * GREEN * line, (q / 128 * .55 + .45) * CREAM, k)
    for (x, y), q in insides:
        tex[y - 9:y + 10, x - 9:x + 10] = q
        known[y - 9:y + 10, x - 9:x + 10] = 1
    tex, known = bake.bleed(tex, known)
    tex = bake.fill(tex * known[..., None], known)
    say('one picture')
    # hair is a material of its own: what is dark on the skull
    P, T, D = S['P'], S['tri'], S['dots']
    c = D[T].mean(1).round().astype(int)
    l = np.array([tex[y - 6:y + 7, x - 6:x + 7].mean() if 8 < y < 4088 and 8 < x < 4088 else 200 for x, y in c])
    m = P[T].mean(1)
    known_ = np.array([HAIR[min(max(y, 0), 4095), min(max(x, 0), 4095)] for x, y in c])
    if HAIR.max() > 0:                                            # (drawn beforehand: dark skin is no hair)
        l = np.where(known_ > .5, 0, 200)
    hair = (S['tp'] == 'head') & (l < np.where(m[:, 2] < .05, 82, 62)) & (m[:, 1] > np.where(m[:, 2] < -.02, 1.66, 1.70)) & ~((m[:, 2] > .085) & (m[:, 1] < 1.765)) & ~((np.abs(m[:, 0]) > .066) & (np.abs(m[:, 1] - 1.702) < .034) & (np.abs(m[:, 2] - .026) < .024))
    parts = [('skin', S, T[~hair & ~S['eye']]), ('eyes', S, T[S['eye']]), ('hair', S, T[hair])]
    parts += [('jersey', M['shirt'], M['shirt']['tri']), ('shorts', M['shorts'], M['shorts']['tri'])]
    parts += [(k, M[n], M[n]['tri']) for k, n in (('socks', 'sockl'), ('socks', 'sockr'), ('shoes', 'shoel'), ('shoes', 'shoer'))]
    parts = [q for q in parts if len(q[2])]                       # (a shaved head has no hair)
    glb.save(sys.argv[3], parts, tex, b['B'], work)
    say('written')


GREEN, CREAM = np.array([44., 104, 74]), np.array([234., 226, 206])

if __name__ == '__main__':
    main(*sys.argv[1:3])
