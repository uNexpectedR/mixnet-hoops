# The players' bodies

`make.mjs` turns four ready bodies from [MakeHuman](https://github.com/makehumancommunity/makehuman) into
`ui/qml/bodies.png`: it moves them onto the skeleton of `ui/qml/Joints.js`, dresses them, and stores each as 80 dots
around by about 800 rows. `court/folk.vert` bends them and `court/folk.frag` paints them.

```bash
git clone https://github.com/makehumancommunity/makehuman
git -C makehuman checkout a8bc2d54
node make.mjs makehuman
```

It prints the number of rows. When it changes, set `rows` and the `Qt.size(80, rows - 1)` in `ui/qml/Court.qml`.
It also prints where crown, eyes, nose, mouth and chin are on each body, and how wide eyes and head are: `CROWN` to
`WIDE` in `court/folk.frag`.
One body has at most 65535 points, which is what `GridMesh` can draw.

`folds.py` makes `ui/qml/folds.png`, the creases of the kit.

`sides.py` makes `ui/qml/sides.png`, the heads from the side: it bends four profiles until ears, eyes, nose, mouth and
chin are where the bodies have them. Its first lines say how to run it.

MakeHuman's base mesh, targets and rig are [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)
(its `LICENSE.ASSETS.md`). None of its program code is used.
