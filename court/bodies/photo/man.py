"""The numbers read off the pictures of this one man, by hand. For another player these are what changes; metres, the soles at
y = 0, x to his right, z ahead. How to find each: README.md"""
import numpy as np

# ---- where the pictures are
SCALE, FLOOR = 549.7, 1072.0   # dots a metre in body.rgb, and the row the soles stand on
MID = (278.0, 274.0, 250.0, 226.0)   # the column of x = 0 (front, back) and z = 0 (the sides) in each view
HEAD, EYES = 1875.0, 512.0           # head.rgb: dots a metre, and the row of the eyes (1.719 m)
HMID = (250.5, 354.0, 249.5, 144.0)  # the column of x = 0 or z = 0 in each of its views

# ---- the head: heights of chin, mouth line, tip of the nose, eyes, crown
FEATURES = [1.5975, 1.6454, 1.684, 1.719, 1.8475]
MOUTH = .0042                        # how much lower the line between the lips goes after that
EYE = .0362                          # from the middle to an eye (on the body it is .0295)
EAR = ((1.6670, .0590), (.0056, .0413), (.0725, .0191))   # an ear: lowest and how high, rearmost and how long, inner and how far out
OPEN = (1.7204, 1.28, .0029)          # the open eye: its middle, how much taller than the body's, how much higher
IRIS = (.0069, .0030)                # iris and pupil, half as wide
TONE = (196., 136., 102.)            # his skin, without any light on it: forehead, cheek and shoulder where they do not shine
EVEN = ((6, .95), (14, .75))         # body, head: over how many steps of the mesh the skin is evened, and how much of it
ROUND = 22                             # how often the ears' points are evened out; 0 leaves them as the body has them
LIPS = .0300                         # from the middle to a corner of the mouth
CROWN = ([1.795, 1.812, 1.834, 1.8475], [1, 1.055, 1.19, 1.50])   # how much wider the top of the skull is than the body's

# ---- the outline from neck to upper arm: height, half width of the skin
OUTER = np.array([[1.36, .255], [1.412, .256], [1.434, .254], [1.455, .247], [1.477, .240], [1.499, .228], [1.521, .196],
                  [1.530, .176], [1.538, .152], [1.549, .129], [1.557, .108], [1.566, .090], [1.581, .072], [1.596, .064]])
# ---- the front edge of the shin, height and z: in the side views the other leg is behind it, only the colours tell them apart
SHIN = np.array([[.5575, .066], [.5275, .064], [.505, .058], [.475, .046], [.445, .034], [.4075, .027], [.355, .021], [.295, .0115], [.265, .0065]])
# ---- the hand: which way it hangs, his right one; how far each joint of a finger bends (degrees), from the index finger
# to the little one; how long it is, stretched
HAND = (.10, -.95, .30)
CURL = np.array([[4, 12, 8], [7, 16, 10], [10, 20, 12], [12, 22, 12]])
REACH = .190
# ---- the leg in the sock: height, inner and outer x, back and front z
SOCK = np.array([[.258, .1015, .1835, -.0850, .0080], [.2074, .1090, .1765, -.0845, .0050], [.158, .1090, .1765, -.0840, .0010],
                 [.090, .1090, .1765, -.0840, .0010]])

# ---- the shoe, his right one: height and z of its front (toe, instep) and of its back, z and half width, z and height of its
# collar, the tongue (height, z, half width), first and last lace (z, half width), leather, collar and tongue, sole, underfoot
SHOE = {'toe': np.array([[0, .178], [.004, .188], [.012, .198], [.020, .2015], [.027, .2015], [.031, .2015], [.038, .2005], [.045, .196], [.052, .187], [.058, .172],
                         [.064, .150], [.070, .128], [.078, .108], [.088, .088], [.100, .070], [.112, .055], [.126, .042], [.140, .032], [.155, .024], [.190, .017]]),
        'heel': np.array([[0, -.106], [.004, -.112], [.012, -.115], [.027, -.115], [.035, -.111], [.060, -.1095], [.085, -.106], [.105, -.099], [.120, -.094],
                          [.135, -.090], [.150, -.088], [.190, -.086]]),
        'half': np.array([[-.115, .030], [-.085, .038], [-.04, .040], [.02, .0425], [.08, .050], [.13, .0525], [.17, .049], [.2025, .038]]),
        'collar': np.array([[-.092, .136], [-.075, .1325], [-.055, .1325], [-.040, .137], [-.025, .146], [-.012, .1515], [0, .153], [.03, .152]]),
        'tongue': [(.098, .064, .0235), (.116, .046, .0265), (.134, .033, .0295), (.150, .0245, .0315), (.166, .0185, .0325), (.180, .0145, .0320), (.187, .0125, .0295)],
        'laces': ((.034, .0215), (.126, .0200)),
        'colours': ((238, 238, 240), (207, 207, 203), (233, 231, 223), (172, 171, 166))}

# ---- the shirt
# the holes' edges, on his right side: measured in the front, back and side views
ARM = np.array([[.162, 1.5445, -.030], [.164, 1.539, .012], [.164, 1.530, .040], [.163, 1.513, .056], [.1635, 1.495, .066], [.1645, 1.459, .073], [.168, 1.427, .074],
                [.172, 1.404, .072], [.176, 1.386, .064], [.180, 1.368, .051], [.183, 1.350, .034], [.185, 1.334, .010],
                [.186, 1.326, -.020], [.185, 1.334, -.056], [.182, 1.350, -.084], [.178, 1.368, -.098], [.173, 1.386, -.107],
                [.169, 1.404, -.111], [.1655, 1.422, -.112], [.161, 1.445, -.112], [.159, 1.470, -.109], [.1605, 1.495, -.101],
                [.162, 1.513, -.090], [.163, 1.529, -.066]])
NECK = np.array([[0, 1.4715, .092], [.012, 1.4775, .091], [.0365, 1.4955, .086], [.0564, 1.5137, .076], [.071, 1.532, .061], [.080, 1.550, .040],
                 [.085, 1.566, .012], [.083, 1.573, -.020], [.074, 1.576, -.046], [.055, 1.576, -.066], [.028, 1.574, -.076], [0, 1.573, -.079]])
# beside the foot of the neck the shoulder is this much lower than the outline alone makes it
DIP = .007
# the top of the shoulder strap, as seen from in front
RIDGE = np.array([[.094, 1.567, -.024], [.110, 1.559, -.022], [.130, 1.551, -.020], [.148, 1.544, -.018]])

# ---- the other three stand on this man's body: their own heads, skin and eyes. PLAYER says who: 2 to 4
SHADE = (1., 1., 1.)                 # his TONE times this is theirs
EYES_ = ((34., 21, 16), (74., 43, 28))   # the iris, dark and light
FEMALE = 0
CHEEK = .0745                        # half the face between the ears
HAIRLINE = None                      # a woman's: z and height, from the nape round the ear to the middle of the forehead
LINE_ = np.array([[-.060, 1.634], [-.030, 1.640], [-.015, 1.656], [-.003, 1.690], [.006, 1.722], [.020, 1.733], [.040, 1.731], [.044, 1.716],
                  [.056, 1.714], [.064, 1.724], [.074, 1.742], [.086, 1.763], [.100, 1.781], [.115, 1.793], [.130, 1.800], [.142, 1.803]])
ARCH = np.array([[0, 1.805], [.030, 1.802], [.048, 1.792], [.058, 1.777], [.065, 1.757], [.070, 1.735], [.074, 1.714], [.080, 1.708]])  # the same from in front: x and height
NEAR = 1.0                           # the camera was so near that the sides of the head, further back, look smaller
FACE = 0                             # 1: the picture from in front has the whole face, and its light is even already
LIPS_ = 0                            # 1: a mouth that stands out less than his
LONG = 0                             # long loose hair: how deep its waves are, its colour
BUN = None                           # the middle of a knot of hair, and how big
ROUND_ = ([1.79, 1.85], [1, 1])        # their hair has no flat top
OTHERS = {2: dict(FEATURES=[1.590, 1.648, 1.677, 1.719, 1.834], EAR=((1.6627, .0650), (.0056, .0400), (.0725, .0191)),
                  CROWN=ROUND_, SHADE=(1.05, 1.12, 1.18), EYES_=((52., 40, 32), (104., 84, 64))),
          3: dict(FEATURES=[1.6035, 1.649, 1.679, 1.719, 1.843], EAR=((1.6665, .0610), (.0056, .0406), (.0775, .0150)), LIPS=.0275,
                  CROWN=ROUND_, CHEEK=.0745, NEAR=1.075, FACE=1, HAIRLINE=LINE_, SHADE=(1.12, 1.24, 1.38), EYES_=((56., 65, 68), (110., 123, 124)), FEMALE=1, LIPS_=.35, LONG=(.0045, (186, 146, 100))),
          4: dict(FEATURES=[1.601, 1.646, 1.680, 1.719, 1.844], EAR=((1.6655, .0620), (.0056, .0420), (.0775, .0150)),
                  CROWN=ROUND_, CHEEK=.0745, NEAR=1.075, FACE=1, HAIRLINE=LINE_, LIPS_=1, LONG=(.0070, (52, 40, 36)), SHADE=(.71, .72, .69), FEMALE=1)}
# what belongs where: across and height on the model in mm, then the dot in the picture (front: 512 wide; side: 1000 wide)
k_ = .7314
MIRROR = 0
OTHERS[3]['MIRROR'] = OTHERS[4]['MIRROR'] = 1
EDGE = None                          # the hairline in the side picture
OTHERS[3]['EDGE'] = [(265, 203), (300, 228), (345, 257), (400, 303), (435, 348), (470, 388), (500, 432), (530, 470), (531, 3000)]
OTHERS[4]['EDGE'] = [(300, 194), (350, 217), (390, 252), (420, 288), (450, 328), (480, 372), (510, 428), (530, 470), (531, 3000)]
FRONT_, SIDE_, KEEP = None, None, (112, 132)
both = lambda x, y, l, r, v, w=None: [(-x, y, l * k_, v * k_), (x, y, r * k_, (w or v) * k_)]
OTHERS[3]['FRONT_'] = (both(38, 1719, 265, 432, 330) + both(54, 1718, 224, 478, 330) + both(57, 1737, 205, 495, 291) + both(39, 1741, 262, 430, 277)
    + [(0, 1682, 350 * k_, 413 * k_), (0, 1674, 350 * k_, 443 * k_), (0, 1649, 349 * k_, 503 * k_), (0, 1606, 350 * k_, 618 * k_), (0, 1800, 350 * k_, 122 * k_), (0, 1843, 352 * k_, 56 * k_)]
    + both(20, 1680, 316, 388, 424) + both(26, 1649, 284, 412, 501) + both(58, 1649, 204, 498, 503) + both(50, 1622, 240, 460, 572) + both(76, 1690, 176, 520, 405)
    + both(82, 1750, 148, 548, 240) + both(74, 1808, 192, 500, 110))
OTHERS[4]['FRONT_'] = (both(38, 1719, 268, 435, 327) + both(54, 1718, 222, 485, 329) + both(57, 1737, 212, 488, 277) + both(39, 1741, 262, 437, 262)
    + [(0, 1682, 350 * k_, 408 * k_), (0, 1674, 350 * k_, 434 * k_), (0, 1649, 350 * k_, 491 * k_), (0, 1606, 350 * k_, 605 * k_), (0, 1800, 350 * k_, 122 * k_), (0, 1843, 350 * k_, 66 * k_)]
    + both(20, 1680, 304, 401, 420) + both(26, 1649, 284, 416, 490) + both(58, 1649, 208, 494, 492) + both(50, 1622, 238, 462, 560) + both(76, 1690, 186, 516, 400)
    + both(82, 1750, 158, 543, 235) + both(74, 1808, 214, 484, 105))
ear_ = lambda *q: [(z, y, u, v) for (z, y), (u, v) in zip(((27, 1719), (37, 1675), (41, 1700), (15, 1705)), q)]
OTHERS[3]['SIDE_'] = ear_((598, 391), (553, 562), (533, 475), (641, 440)) + [
    (165, 1682, 170, 515), (149, 1740, 220, 352), (147, 1722, 226, 400), (133, 1717, 320, 428), (128, 1649, 286, 615), (151, 1655, 218, 604), (139, 1680, 251, 536),
    (133, 1606, 272, 731), (142, 1625, 242, 698), (88, 1590, 395, 732), (45, 1843, 530, 94), (137, 1780, 242, 245), (131, 1807, 285, 174), (105, 1825, 352, 122),
    (-49, 1747, 794, 336), (-30, 1800, 762, 190), (0, 1830, 690, 110), (-26, 1640, 692, 650), (-35, 1590, 715, 770), (75, 1560, 448, 850), (60, 1625, 458, 704), (45, 1655, 516, 628), (108, 1607, 340, 731)]
OTHERS[4]['SIDE_'] = ear_((606, 394), (560, 560), (535, 470), (647, 440)) + [
    (165, 1682, 180, 515), (149, 1740, 226, 352), (147, 1722, 230, 402), (133, 1717, 330, 428), (128, 1649, 272, 618), (151, 1655, 204, 600), (139, 1680, 251, 532),
    (133, 1606, 278, 739), (142, 1625, 236, 695), (88, 1590, 400, 728), (45, 1843, 560, 98), (137, 1780, 245, 245), (131, 1807, 310, 180), (105, 1825, 370, 125),
    (-49, 1747, 812, 336), (-30, 1800, 770, 190), (0, 1830, 700, 112), (-26, 1640, 690, 650), (-35, 1590, 710, 770), (75, 1560, 445, 850), (60, 1625, 460, 700), (45, 1655, 516, 625), (108, 1607, 340, 738)]
import os
PLAYER = int(os.environ.get('PLAYER', '1'))
globals().update(OTHERS.get(PLAYER, {}))
