# MixNet Hoops

Real-time basketball for [Logos Basecamp](https://github.com/logos-co/logos-basecamp), built on
[gamekit](https://github.com/vpavlin/gamekit). One hoop, five courts and three games for one to four players: against
bots, against each other, or two against two. A fourth, Ranked, is played alone and has a leaderboard.

![The start page](pictures/menu.jpg)

| Free Throw Challenge | Around the World |
| --- | --- |
| ![Free throws in the wind](pictures/free-throws.jpg) | ![Three-pointers in the arena](pictures/around-the-world.jpg) |
| **Dunk Contest** | **Ranked** |
| ![A dunk in the inferno](pictures/dunk.jpg) | ![A ranked game on the beach](pictures/ranked.jpg) |

## Install

1. In Basecamp, open **Settings > Package Repositories** and add this address:

   ```text
   https://raw.githubusercontent.com/uNexpectedR/mixnet-hoops/main/logos-repo.json
   ```

2. Open **Applications**, pick **MixNet Hoops** and install it. The packages are not signed, so Basecamp asks first.

Or download `around_the_world_core.lgx` and `around_the_world.lgx` from the latest release and install both by hand, the
core first.

The packages are for macOS (Apple chips) and Linux (x86_64 and arm64). Everybody in a game needs the same version. Only
the leaderboard needs more: Logos Delivery 0.4 or newer (`delivery_module`), from Basecamp's package manager.

## Start a game

![Choosing a player](pictures/players.jpg)

At the first start, pick one of four players, two men and two women, with the arrow keys or a click. The one you picked
glows. If you like, type a name: it is on the back of the shirt, on everybody's screen. Without a name you are Peer 1 to
Peer 4, by your place in the game, and so are the bots. Change player and name later on the start page, or the player
with Esc during a game.

Then pick a game, pick a court (Street, Arena, Beach, Neon or Inferno), and play:

| Button | What it does |
| --- | --- |
| Play now | Starts right away against one to three bots. Needs no connection |
| Start a game for everyone | Puts your game in the list. You warm up until somebody joins |
| Start a game for friends | Gives you a code to send. Only people with the code can join |
| Join a game | Shows the open games, and takes a friend's code |
| Play ranked, Leaderboard | Ranked only: a game alone, and everybody's best |

*More options* has the round length, the number of dunks, the bots and their level.

## Controls

| Key | Action |
| --- | --- |
| Mouse, arrow keys, A and D | Aim |
| Left mouse button or Space | Hold to fill the bar, let go in the green to shoot |
| F or right mouse button | Shout (Free Throw Challenge) |
| Arrow keys or W, A, S, D | Hit the arrows (Dunk Contest) |
| 1 to 4 | Pick a dunk on your turn, otherwise call something out |
| T | Write to everybody. The last messages stay in the chat history on the left for a few seconds |
| Tab | Standings; at the end of a game, the buttons |
| M | Sound on or off |
| Esc | Menu |

The light green part of the bar is a clean shot, which doesn't touch the ring. Other players' balls are see-through, and
balls never touch each other.

On the scoreboard a full ball is a basket, a cross a miss, and a dot a ball still to come. In the free throws a white
ring marks a clean one. Whoever leads has their points in gold.

At the end the winner's best is shown once more; a click or Space skips it. *Play again* starts the next game as soon as
everybody has pressed it, or when the countdown is over. Alone against bots there is no countdown. *Menu* leads back to
the start page, and so does closing the game: it doesn't play on in the background.

## Free Throw Challenge

Everybody throws at the same time: five rounds of three free throws, with 12, 15 or 20 seconds for each round.

| Round | Basket | Clean | What is different |
| --- | --- | --- | --- |
| 1. Warm-up | 1 | 2 | Nothing |
| 2. Wind | 2 | 3 | Wind pushes the ball to one side, harder with every ball. Aim against the arrows |
| 3. Lights out | 3 | 4 | Only the ring and the shooters are lit |
| 4. By feel | 4 | 5 | The bar is hidden until the ball is gone |
| 5. The last second | 5 | 6 | Every heart races |

- **Heart:** it beats faster with every throw, miss and round, and each beat knocks your aim to one side. Shoot between
  two beats, or wait until it calms down.
- **Shout:** makes the others' hearts jump. You start with one, and three out of three in a round earns another, up to
  three.
- **Tie:** a shootout with one ball each, until somebody is ahead.

## Around the World

Three balls from each of five spots on the three-point line, with 45, 60 or 90 seconds on the clock.

- A basket is 3 points. The gold ball, the last at every spot, is 6.
- From the third basket in a row on you are on fire: each further one brings a point more, until you miss. The most
  possible is 72.
- The scoreboard shows everybody's balls as they land. The final score follows when the last ball is down.
- **Tie:** whoever finished sooner wins.

## Ranked

Around the World alone, with 60 seconds for the 15 balls. Points count as above: 72 is the most possible.

- Every spot has its own wind and its own distance. Aim against the arrows, and look where the green is.
- They are drawn from public randomness for each game: no two games are the same, but all are equally hard.
- *Post score* puts a finished game on the leaderboard. Nothing is sent before that.
- **Order:** most points first, then the shorter time.

A game that starts without a connection to the internet is for practice and can't be posted.

## Dunk Contest

One after the other, two to four dunks each.

1. Pick a dunk.
2. After 3, 2, 1, press each arrow as it reaches the ring. Within 45 ms is perfect, 95 ms good, 150 ms just in time.
3. The dunk goes in if you hit the blue arrow (the take-off) and at least half of the arrows.

Five judges give up to ten points each. Showing the same dunk again costs five points. **Tie:** the
better best dunk wins.

| Dunk | Arrows | Points if perfect |
| --- | --- | --- |
| Tomahawk | 4 | 41–45 |
| Windmill | 5 | 45–48 |
| 360 | 6 | 46–50 |
| Between the legs | 7 | 50 |

## Two against two

All games but Ranked can be played in teams: **Team Fire** in black and red, **Team Storm** in blue. The points of both
players count together. Bots fill the empty places, a friend who joins takes over from a bot at once, and a bot plays on
for whoever leaves. *Your team* in the Esc menu changes sides from the next game on.

## Connections and data

- **Games are peer to peer.** They go straight from player to host when both networks allow it, and through a relay when
  they don't. Packets are encrypted between player and host.
- **The game does not run over a mixnet.** Players who connect directly can see each other's internet address, and a
  relay sees the addresses of the players it connects.
- **Open games** are found through relays, and relays through Logos service discovery or on the same home network.
- **Help others connect** turns your Basecamp into a relay on UDP port 47700. It is off by default.
- **The host is trusted** in games with others: its count is the final score, and there is no leaderboard for them.
- **A posted score is public:** it goes to everybody over Logos Delivery with your name, the time and the recording of
  your throws, signed with a key made for that game. It can't be taken back. Every leaderboard plays the recording again
  and leaves out what doesn't come out the same. That proves a game followed the rules, not that a person played it.
- **A ranked game** gets its public randomness from [drand](https://drand.love) over HTTPS when it starts.
- **Stored on your machine:** your name, settings, best scores, the key your games are known by, the relays that
  answered, the scores you posted and the leaderboard. There is no account, and no usage data is collected.

## Build

```bash
nix build ./core#lgx-portable -o result-core
nix build .#lgx-portable -o result-ui
```

Development builds of Basecamp need `#lgx` instead of `#lgx-portable`. The workflow `.github/workflows/packages.yml`
builds the packages for macOS and Linux and merges them into one file for each module.

Run the tests with `core/test/run.sh`, or with `SAN=address,undefined core/test/run.sh` for the sanitizers. After
changing a shader, run `court/build.sh`.

`verifier/build.sh` builds the checker for ranked games as WebAssembly, the same file on every machine, and
`verifier/check.sh` compares it with the game on recorded, changed and broken games.

## How it works

A shot is three numbers: which ball, how hard and how far beside the ring. Your own ball flies at once on your machine.
The host passes the numbers on, and every other screen plays the same flight from the start, so a late message delays a
ball but never makes it jump. The host works out every ball itself. This takes about 1 kB/s for each player.

A dunk is its number, a seed and how far off each key was. Keys are timed on the dunker's own machine, so the connection
doesn't matter. The others watch 450 ms later, and every screen works out the same moves and the same judges.

A ranked game is a list of throws and when they were made. Its rules count in whole numbers only, so the core, every
leaderboard and the checker get the same points from the same recording. A small proof of work after each of the first
four spots shows that the time has really passed.

| Path | Contents |
| --- | --- |
| `core/src/hoop.*` | A ball's flight: ring, board, net and floor, the same on every machine |
| `core/src/match.*` | Around the World, and what all games share: clock, scores, teams, bots |
| `core/src/free.*` | The Free Throw Challenge |
| `core/src/dunk.*` | The Dunk Contest |
| `core/src/play*.*` | The host and the player's screen, on gamekit's `Room` |
| `core/src/around.h` | Spots and points, for Around the World and Ranked |
| `core/src/ranked.*`, `flight.*` | Ranked: the rules, and a ball's flight in whole numbers |
| `core/src/ranked_play.*` | Ranked on the screen, and its leaderboard, on gamekit's `Host` |
| `core/src/games.*` | One entrance to all games for the view |
| `core/src/sound.*`, `speaker.*` | All sounds, computed at the start, and the audio output |
| `core/rt/`, `ui/qml/Rt*.qml` | gamekit's real-time kit, copied unchanged with `sdk/vendor.sh` |
| `core/gk/`, `core/wasm/` | gamekit's kit for games that can be checked, copied unchanged |
| `verifier/` | The checker for ranked games |
| `core/test/` | The tests |
| `court/` | The shaders for the courts, the players and the weather |
| `court/bodies/` | Makes the players' bodies, the creases of their kit and the sides of their heads |
| `ui/qml/Main.qml` | The game on the screen: aiming, keys, scores |
| `ui/qml/Menu.qml`, `Who.qml` | The start page and the choice of player |
| `ui/qml/ScoreBoard.qml`, `ScoreLine.qml`, `Mark.qml` | The scoreboard, a player's line on it, and a ball in that line |
| `ui/qml/Ending.qml` | The end of the other games: standings, *Play again*, *Menu* |
| `ui/qml/Result.qml`, `Ranks.qml` | The end of a ranked game, and the leaderboard |
| `ui/qml/Chat.qml`, `Box.qml`, `Fact.qml` | The chat history, the look all boxes share, and a number in one |
| `ui/qml/FreeThrows.qml`, `Mood.qml` | The free throws' display, and their light and heartbeat |
| `ui/qml/Wind.qml` | The wind in the free throws and in Ranked |
| `ui/qml/Court.qml`, `Place.qml`, `Camera.qml`, `Joints.js` | Drawing the court, the camera, and the players' movements |
| `logos-repo.json`, `catalog/` | The address for Basecamp's package manager, and the packages it lists |

## Licence

[MIT](LICENSE-MIT) or [Apache 2.0](LICENSE-APACHE-v2), like gamekit. You may build, mirror and redistribute the
packages. Courts, icon and sounds are made for this game and generated by its own code. The players' bodies come from
MakeHuman's assets (CC0 1.0), see [`court/bodies`](court/bodies/README.md). Their faces, hair and skin are pictures made
for this game, `ui/qml/people.png` and `sides.png`, and show no real people.
