# A player from pictures

These scripts make a 3D model, `player-1.glb`, from pictures of one man, and from that the two images the game draws:
`ui/qml/player.png` (points, bones, and the order of the triangles) and `ui/qml/player-paint.jpg`. The starting form is
MakeHuman's body (CC0, see `../README.md`). The pictures themselves are not in the repository.

## Pictures

One man in one pose, arms a little away from the body, even soft light, a plain light background, 2000 x 1125, four
views side by side: front, his left side, back, his right side.

1. the whole body in the kit; the kit in one colour, its seams in another, light one
2. head and bare shoulders

Further angles help to compare; the scripts do not read them. Views that are three-quarter would.

## Steps

`WORK` is a folder outside the repository. Python needs numpy only.

| step | command | time |
|---|---|---|
| pictures to bare RGB (`WORK/body.rgb`, `WORK/head.rgb`: 2000 x 1125 x 3 bytes) | any image program | - |
| the body, posed as in the pictures | `node base.mjs makehuman WORK/base.json` | 2 s |
| the model | `python player.py WORK makehuman/makehuman/data/3dobjs/base.obj WORK/player-1.glb` | 50 s, 3.5 GB of memory at its peak |
| read it back, count, bend each joint | `python check.py WORK/player-1.glb check.png` | 10 s |
| its outline against the pictures', and a grey draw | `python measure.py WORK WORK/player-1.glb grey.png` | 10 s |
| what the game reads | `python game.py WORK/player-1.glb` | 20 s |

`game.py` prints `rows` and `Qt.size(1, n)`. When they change, set `rows` and `strip` (n) of that player in the list
`players` of `ui/qml/Court.qml`. The bones of the model
at rest are in `armOf`, `legOf` and `palm` in `court/folk.vert`, and in `common.py` (`stance`, `PALM`): they must agree.

What the files do: `man.py` numbers of this man; `skin.py` fits the body to the outlines; `kit.py` shirt, shorts, socks,
shoes; `bake.py` pictures to paint; `player.py` runs them; `glb.py` reads and writes the model; `view.py` draws without
a window.

## Players 2 to 4

They share the first player's body and kit pictures. `PLAYER=2` to `4` in the environment of `player.py` and `game.py`
picks the head's measures, skin tone and eyes at the end of `man.py`; `figure.py` moves the finished model of players 3
and 4 to a woman's proportions (its shoulder width must agree with `Joints.js` and `armOf` in `court/folk.vert`).
`WORK` has two more files, both in the layout of `head.rgb`:

- `hair.gray`: 2000 x 1125 x 1 bytes, where hair is. Needed for fair hair and dark skin, which brightness cannot tell apart.
- `front.rgb` (512 x 512) and `side.rgb` (1000 x 1000, looking left): the two pictures of a woman's head. `game.py <model.glb>
  <work folder>` lays them on the model (`head.py`, pairs of points in `man.py`) and adds the long hair (`figure.py`). It
  needs Pillow for the JPEG.
- `hairfill.rgb`: the same as `headfill.rgb` for hair alone.
- `headfill.rgb`: `head.rgb` with its colours carried on past the outline, so that no background gets onto the head.

## Numbers

- `man.py`: read off the pictures by hand, all of them this man's. Most take a zoomed picture and
  `x = (column - middle) / SCALE`, `y = (FLOOR - row) / SCALE`.
- Still inside the scripts and also his: the profile of the shoe (`shoe`), crotch and hem of the shorts (`shorts`), the
  size of the chest muscles and shoulder blades (`chest`), where the face goes over into the side views (`player.py`),
  the rest pose (`common.py`).
- General: the weights, the seams, the unwrap, the light taken out of the pictures, everything in `glb.py`, `view.py`
  and `game.py`.

## For the next player

| | carries over as it is | needs his own pictures |
|---|---|---|
| colour | evening of every picture before they are laid together, and once more over the whole skin (`bake.evened`); extra evening of shins, knees and elbows; soft light and lamp colour for skin (`skinLit`, `court/folk.frag`); the drawn iris (`bake.eyeball`); folds of the cloth as light, not as paint | `TONE`: his skin where it does not shine; `EVEN` if he has more marks or hair on his skin; colour of the iris, hair and lips |
| shape | fit to the outlines; fingers apart and curled (`hands`); lips closed and level (`lips`); ears moved whole and evened out (`even3`); the line from nose to lip; soft armpit and skin tied to the cloth at the armhole (`kit.close`); sole, collar, tongue and laces (`kit.shoe`) | everything in `man.py`: ear, eye opening, mouth, shin line, hand, shoe, armhole, neck, `DIP` beside the neck, crown |
| movement | shoulder, upper arm and the knees' two lengths (`court/folk.vert`, `ui/qml/Joints.js`) | the resting joints in `armOf`, `legOf`, `palm` and `common.py`; lengths of thigh and shin in `kneel` |

`Joints.js` and `folk.vert` do this for `look` 0 only: a second model needs the same condition for its number, and its
own place for `player.png` and `player-paint.jpg`.

## Checks, and what they do not tell

- `check.py`: skin and hair share one border, so both print the same number of open edges; together they are closed.
  Shirt, shorts, socks and shoes are open where a body goes in. The joints there bend one by one and further than in the game.
- `measure.py`: outlines only. A chest without any muscles passes it: look at the grey draw.
- Then in the game: standing, running, dribbling, shooting, both arms up, the dunk; from in front, the side and behind; and face,
  armhole, hand and shoe close up.

## Mistakes not to repeat

- Dropping skin that clothes hide by rays alone also drops the inner arm beside the shorts. It looks like pale paint and is a hole.
- Skin and the cloth on it need the same weights at the shoulders, or skin comes through when the arms go up.
- What no picture shows takes its colour along the surface. In the unwrap its neighbour can be the background.
- The side pictures are lit differently from the one in front: match their brightness where both see him, before blending.
- The pictures hold their own shade. Lit again by every small fold of the mesh a face gets hard: `calm` in `game.py`.
- Folds as brightness do not show on black cloth. They have to turn the light (`lean` in `court/folk.frag`).
- Laces and seams of a shoe do not survive projection: `shoepaint` draws a plain shoe instead.
- An arm that goes up, three things at once. Half-way between two directions must be a turn: mixing the axes collapses when
  they point apart. What the elbow turns the upper arm round itself has to come in along the arm, not all at the shoulder.
  And the shoulder itself has to rise and go in (`raise` in `ui/qml/Joints.js`), with the hand kept where it is.
- Skin next to an armhole needs the cloth's weights on the side of the ribs only. On the arm's side too, it hangs from the arm like a web.
- Outlines give the width of a sloping shoulder badly: 6 mm of height are 40 mm of width. Compare the height there. The front
  and the back picture differ by as much themselves.
- Look at flat, unlit paint beside the picture first. A face that looks old and stern can be shape, paint or light, and
  the lamps on the court hang high: hard light burns the shoulders and leaves the face dark.
- Legs of the wrong length stand with bent knees: the joints have to know the model's own lengths.
- Compare speed in turns, old and new, at least four times each. Single slow frames come in both.
- Dark skin below the neck is shade, not hair: an evening that spares hair leaves it as brown patches (`player.py`).
- One strip has at most 65535 points; that is about 50,000 triangles.
