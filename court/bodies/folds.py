# folds.py <picture of the four, front over back> <folds.png>: the creases of their white kit, as light and dark around
# 128
import sys
from PIL import Image, ImageFilter, ImageChops

im = Image.open(sys.argv[1]).convert('RGB')
W, H = 192, 384
out = Image.new('L', (W * 8, H), 128)
# of each: middle across, eyes and feet down, middle across from behind
for k, (cx, ey, ft, cb) in enumerate([(411, 77, 543, 411), (803, 64, 543, 804), (1197, 92, 543, 1197),
                                      (1588, 91, 543, 1588)]):
    m = 1.70 / (ft - ey)  # metres a dot
    for b in (0, 1):
        x = cb if b else cx
        o = ey + (549 if b else 0)
        box = (x - .26 / m, o + (1.70 - 1.58) / m, x + .26 / m, o + (1.70 - .52) / m)
        g = im.transform((W, H), Image.EXTENT, box, Image.BICUBIC)
        L = g.convert('L')
        hsv = g.convert('HSV')
        s = hsv.split()[1]
        # the cloth: light, and without colour
        mask = ImageChops.multiply(s.point(lambda v: 255 if v < 26 else 0), L.point(lambda v: 255 if v > 172 else 0)
                                   ).filter(ImageFilter.MinFilter(3)).filter(ImageFilter.MedianFilter(5))
        fill = Image.composite(L, Image.new('L', (W, H), 0), mask)
        bl = lambda r: (fill.filter(ImageFilter.GaussianBlur(r)), mask.filter(ImageFilter.GaussianBlur(r)))
        # a crease is what differs from the cloth around it
        (a, am), (c, cm) = bl(1.0), bl(16)
        A, AM, C, CM = [list(q.getdata()) for q in (a, am, c, cm)]
        M = list(mask.getdata())
        r = Image.new('L', (W, H))
        v = []
        for i in range(W * H):
            if AM[i] < 200 or CM[i] < 30:
                v.append(128)
                continue
            q = (A[i] / AM[i]) / (C[i] / CM[i])
            v.append(int(max(0, min(255, 128 + (q - 1) * 128 * 5))))
        r.putdata(v)
        out.paste(r.filter(ImageFilter.GaussianBlur(.6)), ((2 * k + b) * W, 0))
out.save(sys.argv[2], optimize=True)
