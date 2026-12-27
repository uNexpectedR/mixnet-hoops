# The players' bodies

The four players are skinned models with painted surfaces, made by the scripts in [`photo`](photo/README.md).
`court/folk.vert` bends them, `court/folk.frag` paints and lights them, and `Crew` in `ui/qml/Court.qml` draws them
into a picture of colours and one of distances, which `court/play.frag` (`models`) puts into the court.

| Player | `look` | Files in `ui/qml` |
|---|---|---|
| 1 | 0 | `player.png`, `player-paint.png` |
| 2 | 1 | `player2.png`, `player2-paint.png` |
| 3 | 2 | `player3.png`, `player3-paint.png` |
| 4 | 3 | `player4.png`, `player4-paint.png` |

`PLAYER=2 python player.py …` and `PLAYER=2 python game.py …` build player 2; the numbers of each are in
`photo/man.py`, and `photo/figure.py` holds the proportions of players 3 and 4. When a model is built again, set the
`rows` and `strip` that `game.py` prints in the list `players` of `ui/qml/Court.qml`.

The bodies start from [MakeHuman](https://github.com/makehumancommunity/makehuman)'s base mesh and rig, which are
[CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) (its `LICENSE.ASSETS.md`). None of its program code is
used.
