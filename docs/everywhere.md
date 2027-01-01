# What was good for some apps, for all of them: 0.47.0

Requested by the user: look at everything that was made better only in some apps, check, and bring it to the whole firmware where it is
possible. Status: compiled, tested with logic tests and seen in the simulator (`docs/ui/everywhere/`). **Not tried on the device**: frames per
second, touch and motor can only be judged there.

| What | Before, only in | Now |
|---|---|---|
| All the 466x466 pixels of the panel | menus, apps with texts, games for two, Deep Dive, Watch | every game, Dice, Your Turn, Pet, Daily Challenge, Trophies, Flight School, Aquarium and Snow Globe |
| Fewer pixels by itself when it is too slow | motion games and games for two | the classics and the screensavers too |
| Shapes written straight into the memory | circles, round rectangles, lines | rectangles, triangles, polygons, arcs, **texts** and turned pictures |
| Vibration | games for two, Deep Dive, alarms, Motion Guard | every motion game, Snake, Bricks, Marble Maze, Sequence, the turn clock |
| A tap counts wherever it is, and with the real buttons | Deep Dive, Moon Lander, Meteor Field, Gone Fishing | Tiny Planet, Safe Cracker, Lighthouse, Paper Pilot, Sky Glider, Mail Plane, Reflex; instructions and pause of the games |
| A press counts when the finger touches | games | Stopwatch, and the turn clock of Your Turn |

## What stays as it was, and why

- **RPS, Starry Night and the cats:** made of pixels on purpose, at 340x340. More pixels would only make them slower.
- **Title of a motion game, instructions of the flying ones, Flight School:** PREV and NEXT choose there, so only the middle goes on.
- **Final Approach:** PREV and NEXT are the power, the middle the flaps.
- **The card at the end of a classic:** only the middle starts again, because a hand that was playing with PREV and NEXT would skip the score.
- **Dice:** no vibration when they stop, the sensor would take it for another shake.
- **Rules of the games and messages of the games for two:** not touched.

## Sharpness

`look::openScreen()` and the two game engines ask for all the pixels; there is no `.sharp` in `GameInfo` any more. Settings, Display, Full
Sharpness off turns it off everywhere. In a game or a screensaver where more than half of 60 pictures take 34 ms or more, it
goes back to fewer pixels by itself until the device starts again; the log says "slow: fewer pixels".

What is drawn once and then copied is a `motion_game::Layer`, also in Gyro Pong, Mail Plane and Your Turn. Gyro Pong and Lighthouse draw their
field at each picture: cheaper than copying it. `Canvas::copySeen()` copies only what the round glass shows.

## Faster drawing

Compared with the library, or with the code before, on thousands of random shapes in the simulator, with few and many pixels:

| Shape | Result | Time with all the pixels |
|---|---|---|
| Texts | the same pixels | 51 to 14 us |
| Polygons | the same pixels | 42 to 12 us |
| Turned pictures (Safe Cracker, Safe Heist) | the same pixels | 33 to 20 us |
| Triangles | the same pixels | 5.2 to 4.4 us |
| Rectangles | the same pixels | as before |
| Arcs | now with soft edges | 14.5 to 20 us |

Time to draw a picture, in the simulator. The third column is the one to compare: with 1.9 times the pixels most games cost between 1.1
and 1.6 times what they did. **An estimate, not a measurement of the device.** It was taken with other things running: 10% more or less.

| Game | 0.46.1, few pixels | 0.47.0, few pixels | 0.47.0, all the pixels |
|---|---|---|---|
| Tea Time | 200 us | | 288 us |
| Gyro Pong | 243 us | 162 us | 285 us |
| Meteor Field | 321 us | | 280 us |
| Final Approach | 205 us | 174 us | 234 us |
| Lighthouse | 159 us | | 222 us |
| Moon Lander | 168 us | | 221 us |
| Sky Glider | 167 us | | 209 us |
| Tiny Planet | 138 us | 126 us | 186 us |
| Safe Cracker | 124 us | 87 us | 186 us |
| Paper Pilot | 141 us | | 182 us |
| Gone Fishing | 124 us | | 175 us |
| Ski Slalom | 80 us | 86 us | 134 us |
| Mail Plane | 79 us | 61 us | 115 us |
| Deep Dive | all of them already | | 90 us |
| Snake | 47 us | 29 us | 77 us |
| Marble Maze | 43 us | | 72 us |
| Bricks | 46 us | | 65 us |

On the device more pixels must also be sent to the panel, so some games may make fewer pictures than with 0.46.1.

## Vibration

`haptics::Touch` (40 ms) is something felt under the hand: a nibble, a wheel on the ground, a number found. `haptics::Blow` (180 ms) is what
went wrong or cannot wait: a crash, a life lost, a fish that bites, the time of a turn that is over. Settings, Sound, Vibration turns all of them off.

## To try on the device

| # | Test | If it fails |
|---|---|---|
| 1 | Check-up after each game: frames per second, "Draw N, display M of K ms", first of all Tea Time, Gyro Pong, Meteor Field, Final Approach, Lighthouse | Full Sharpness off, or `frame_log::Sharpness` |
| 2 | A game that turns softer after two seconds: which one | the same |
| 3 | Texts everywhere: no letter cut or with wrong colors | `gfx::CanvasFont` |
| 4 | Aquarium and Snow Globe are smooth, and use the battery as before | `true` at their row in `screensaver.cpp` |
| 5 | Vibration in Gone Fishing, Tea Time, Moon Lander, Snake: enough, too much? And does it move what is steered with the sensor? | `Touch` and `Blow` in `haptics.h` |
| 6 | Mail Plane, Sky Glider, Safe Cracker, Reflex: a tap at the sides and the two buttons do the same as the middle | `Controls::anyTapped()` |
| 7 | Stopwatch and turn clock: they answer at the touch | `useImmediateTouch()` |

In the simulator `CHAIN_CAPTAIN_SIMU_SCREENSAVER=snow-globe` chooses the screensaver; it starts after 30 seconds.
