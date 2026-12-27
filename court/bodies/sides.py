"""The heads seen from the side, for folk.frag: ui/qml/sides.png.

    SIDES=1 node make.mjs <makehuman> | grep SIDE | cut -c6- > shape.json
    python3 sides.py <four profiles, looking left, two by two> shape.json

Each profile is bent until ear, eyes, nose, mouth, chin and the back of the head are where the body has them: then a
place on the head is a place in the picture, z from -0.075 to 0.215 and y from 1.855 down to 1.565, 512 dots each.
"""
import json, os, sys
from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
N, SPAN, Z0, Y1 = 512, 0.29, -0.075, 1.855
# in thousandths of a profile: crown, eyes, tip of the nose, mouth, chin; ear left, top, right, bottom; tip of the nose
# across; and where the head ends at the back where hair hangs before it
MARKS = [((72, 395, 500, 598, 745), (533, 378, 658, 550), 182, None),
         ((78, 395, 500, 588, 750), (540, 362, 662, 548), 173, None),
         ((72, 420, 515, 610, 735), (523, 388, 643, 563), 170,
          ((400, 780), (450, 745), (520, 728), (600, 708), (650, 690), (700, 692), (750, 705), (800, 730),
           (1000, 830))),
         ((75, 418, 520, 612, 740), (522, 393, 650, 560), 178,
          ((440, 800), (480, 785), (540, 720), (600, 672), (700, 680), (750, 695), (800, 725), (1000, 850)))]


def along(v, pairs):  # straight from one pair to the next, and on past the last
    for i in range(len(pairs) - 1):
        a, b = pairs[i], pairs[i + 1]
        if v <= b[0] or i == len(pairs) - 2:
            return a[1] + (b[1] - a[1]) * (v - a[0]) / (b[0] - a[0])


def step(a, b, v):
    t = min(1.0, max(0.0, (v - a) / (b - a)))
    return t * t * (3 - 2 * t)


def ends(px, w):  # the first and the last dot of a row that is not the wall behind
    rows = []
    for y in range(w):
        on = [x for x in range(4, w - 4) if min(px[x, y]) < 178 or max(px[x, y]) - min(px[x, y]) > 26]
        rows.append((on[0], on[-1]) if len(on) > 12 else None)
    for y in range(w - 2, -1, -1):
        rows[y] = rows[y] or rows[y + 1]
    near = [rows[max(0, y - 6):y + 7] for y in range(w)]
    return [(max(r[0] for r in q), min(r[1] for r in q)) for q in near]


def main():
    sheet, w = Image.open(sys.argv[1]).convert("RGB").resize((2000, 2000)), 1000
    shape = [json.loads(s) for s in open(sys.argv[2])]
    folk = Image.open(HERE + "/../../ui/qml/people.png").convert("RGB")
    out = Image.new("RGB", (4 * N, N))
    for look, (rows, ear, nose, behind) in enumerate(MARKS):
        s = shape[look]
        img = sheet.crop((look % 2 * w, look // 2 * w, look % 2 * w + w, look // 2 * w + w))
        img = img.filter(ImageFilter.GaussianBlur(0.6))
        px, edge = img.load(), ends(img.filter(ImageFilter.GaussianBlur(3)).load(), w)
        down = [(-v, r) for v, r in zip(s["own"], rows)]
        back = [(-y, b) for y, _, b in reversed(s["o"])]
        front = max(f for y, f, _ in s["o"] if 1.66 < y < 1.70)
        ex, ey, ez, eh = (ear[0] + ear[2]) / 2, (ear[1] + ear[3]) / 2, s["earZ"], s["earY"]
        wide = (ex - nose) / (front - ez)
        res = Image.new("RGB", (N, N))
        put = res.load()
        for j in range(N):
            y = Y1 - (j + 0.5) / N * SPAN
            v = min(w - 2.0, max(rows[0] + 9.0, along(-y, down)))
            b = max(-0.058, min(0.0, along(max(-1.835, -y), back)))
            for i in range(N):
                z = Z0 + (i + 0.5) / N * SPAN
                e = step(2.1, 1.1, (((y - eh) / 0.036) ** 2 + ((z - ez) / 0.0225) ** 2) ** 0.5)
                r = v + e * (ey - (y - eh) / 0.036 * (ear[3] - ear[1]) / 2 - v)
                lo, hi = edge[int(r)]
                if behind and r > behind[0][0]:
                    hi = along(r, behind)
                u = ex - (z - ez) * wide if z > ez else ex + (z - ez) / (b - ez) * (hi - 8 - ex)
                u += e * (ex - (z - ez) / 0.0225 * (ear[2] - ear[0]) / 2 - u)
                u = min(hi - 8.0, max(lo + 9.0, u))
                x0, y0 = int(u), int(r)
                fx, fy = u - x0, r - y0
                c = zip(px[x0, y0], px[x0 + 1, y0], px[x0, y0 + 1], px[x0 + 1, y0 + 1])
                put[i, j] = tuple(int((a * (1 - fx) + q * fx) * (1 - fy) + (m * (1 - fx) + n * fx) * fy + 0.5)
                                  for a, q, m, n in c)

        # the light of the picture from the front, measured on the cheek
        def mean(im, box):
            return im.crop(box).resize((1, 1), Image.BOX).getpixel((0, 0))
        at = lambda y, z: (int((z - Z0) / SPAN * N), int((Y1 - y) / SPAN * N))
        cx, cy = at(1.690, 0.098)
        want = mean(folk, (72, look * 288 + 158, 84, look * 288 + 174))
        have = mean(res, (cx - 14, cy - 14, cx + 14, cy + 14))
        gain = [min(1.35, max(0.7, a / b)) for a, b in zip(want, have)]
        print(look, want, have, [round(g, 2) for g in gain])
        lit = [c.point(lambda q, g=g: min(255, int(q * g + 0.5))) for c, g in zip(res.split(), gain)]
        out.paste(Image.merge("RGB", lit), (look * N, 0))
    out.save(HERE + "/../../ui/qml/sides.png", optimize=True)


main()
