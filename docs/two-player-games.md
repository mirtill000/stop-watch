# Games for two devices

Made for the Chain Captain in its 0.38.0 (`mirtill000/cap-chain`, `e42b6ab`), here since 0.39.0. Two Capitanos play together without a
network: Chain Captain and StopWatch, or two equal ones. In Games, **Two Players**.
Status: compiled; seen in the simulator between two StopWatch and between a StopWatch and a
Chain Captain. The user tried the first five of them on the two devices, with the 0.38.0 of the Captain: "it all works very well", Ring
Pong slightly slow, no measurements. **Sumo and Defuse were never tried on the devices.** How they were chosen: `docs/two-devices.md`.

## Use

1. Open the same game on both devices and tap to search.
2. The first time each one shows the name of the other ("StopWatch 4F2A", from its address): **tap on both**. Then they know each other,
   in all the games.
3. The instruction, a tap, and the game begins when both are ready. After the result, "Again" is accepted on the other side.

If the other one is silent for a second the game waits; after 10 seconds, or if it leaves, both are told. Home closes the game.

Since 0.42.1 (from the Chain Captain, 0.38.1, `ce5f1e5`), once the two are together **Home asks first: "Leave the game?"**. The choice is on
Stay. Tap Stay or Leave; or NEXT to choose Leave and a tap out of the card, in the middle, to confirm. Home again, or 10 seconds without an
answer, go on with the game. Meanwhile it is paused on both, and the other one reads "The other one paused". Pictures:
`docs/ui/two-players/leave*.png`. Status: compiled and seen in the simulator, also with a Captain.

| Game | What it is | Hands |
|---|---|---|
| **Duel** (W1) | press at the star, not before and not at the duck; the first to three points | the yellow and the blue button, or a touch |
| **Sea Battle** (W3) | 7x7 sea, ships of 4, 3, 2 and 2 that never touch; who hits shoots again | arrows for another fleet; slide a finger to aim, then the button Fire; the two buttons move the aim by one square |
| **Ring Pong** (W12) | a round field, everyone defends the nearer half; the first to five points | turn the device |
| **Sumo** (W4) | two marbles on a table that shrinks: push the other one out; the first to three points | tilt; the yellow or the blue button is a dash, a touch too |
| **Spy Code** (P9) | hide four numbers from 1 to 6, then open the code of the other one: each try tells how many are in place and how many are elsewhere; eight tries | tap a number on the edge; the buttons change it, "Try" sends |
| **Safe Heist** (W8) | one turns the dial of Safe Cracker without hints, the other one feels the clicks and says stop | turn, OK; OK says stop |
| **Defuse** (W7) | together: one has the bomb, the other one its manual, and they talk; then they change | tap to choose, tap again to press; or arrows and a tap |
| **Blind Pilot** (P6) | together: one steers a submarine without seeing, the other one has the chart and tells the way; then they change | tilt; with the chart, a tap lights up the sea for the pilot |
| **Liar's Dice** (P7) | say how many dice of a face there are in all, always more, or call the lie; the first to three points | shake or tap to roll; a tap on a face, on - and +, on "Say it" or "Liar!" |
| **Tug of Worlds** (P8) | grow with the small worlds until the other planet can be eaten; the first to two points | tilt; a tap or a button is a dash |
| **Pet Visit** (W11) | the pet goes to the other device; treats and ball, better together | arrows and OK |

- **Duel:** each device measures its own player from when its display shows the star. The radio only carries the results.
- **Ring Pong:** each device decides only what happens in its half and tells the other one: a slow radio delays a ball, never takes
  it away. The paddles shrink and the ball speeds up while a rally lasts.
- **Safe Heist:** who has a motor listens; two equal devices take turns. Without a motor the clicks are light, rings and sound.
- **Pet Visit:** the pet at home stays saved, and gets what happens to the copy that travels. When the link breaks everybody is at
  home: nothing is lost or doubled. An egg can only host.

- **Spy Code**, since 0.49.0: both hide a code in 45 seconds and try at the same time, 60 seconds for each try. Who opens the other one
  with fewer tries wins; with the same tries, who took less time. Seen with two simulators, also with 40% of the messages lost. The
  Captain needs the same game to play it (`GameId::SpyCode`, after Tug of Worlds).
- **Sumo**, since 0.43.0 (Captain 0.39.0, `6840e7b`): everyone is below, in blue. Both devices move everything, so the own marble answers at
  once; only the host decides who falls, and it waits before its own push as long as that of the guest travels. The dash is ready again after
  2.5 seconds, when the ring around the marble is gold; it goes where the hand tilts, or to the other marble if it is flat.
- **Defuse**, since 0.43.0: bomb and manual come from the same seed, another one each game: the manual cannot be learned. 150 seconds, three
  parts; after each defused bomb one more part, up to six, and 20 seconds more. A mistake costs 10 seconds, the third one explodes.
  - Wires: the first true rule of four tells which one of the five to cut.
  - Symbols: one row only of the manual has all four; they are pressed in its order.
  - Lights: a sequence of colors, a button for each. A mistake starts it again.
  - Dial: a letter and how many lamps are lit tell the number.

New here since 0.44.0, chosen by the user after "the best ones are Tiny Planet, Safe Cracker, Sea Battle, Sumo and Defuse":

- **Blind Pilot:** 90 seconds, three chests and then the port at the top. Three mines sink the submarine. The pilot sees only the water that
  goes by, and hears and feels that a mine is near, not on which side. Who has the chart can light up the sea around the submarine twice,
  for a second and a half. Each time they arrive there are two more mines, and from the second level some of them move. Everything can
  always be reached: tested on 2400 seas. Only the pilot moves things; the other device is told.
- **Liar's Dice:** five dice each. A one counts as any face, so nobody says ones. Who is wrong gives a point, loses a die and begins. The
  dice come from the same seed on both: no message carries them. On the yellow and the blue button, the next thing that can be said, with "Liar!"
  before the least. No radio is ever in a hurry here.
- **Tug of Worlds:** bouts of 75 seconds at most; in the last 45 the space closes. Gray worlds with a red edge are larger: they take away
  12%. The other one can be eaten when it is 12% smaller, and both are told. A dash costs 6%. When the time is up the larger one wins. Both
  devices know where every world is from the seed and the clock; each one decides only for its own planet, also whether it was eaten, and the host gives the points.

## On the StopWatch

Only what is around the rules changes. `common/link`, the `*_rules` files and the messages are the same as on the Chain Captain.

- **Feeling:** `feel.cpp` uses the motor, that is only on or off: a stronger pulse is a longer one, from 20 to 200 ms. Below a tenth
  of the strength nothing is felt, and a weak pulse does not cut a strong one short. Off in Settings, Sound, Vibration.
- **Safe Heist:** with a Chain Captain the StopWatch always listens, and the clicks are only felt: every ring on the display is the same.
  When Vibration is off the instruction says it, and where to turn it on, also to who will listen only in the next round.
- **Touch:** in Duel, Ring Pong and Safe Heist a finger counts at once, without swipes, only while they are played
  (`GameInfo::quick`). Duel suggests the two buttons: the touch chip is read less often and answers later.
- **Sea Battle:** since 0.45.0 the aim follows the finger, with its row and column lit up to the edges because the finger covers the square. It
  goes to the nearest square that is not known yet. When the finger leaves nothing is fired: the button Fire does it, or the aim can be
  moved again, also by one square with the yellow and the blue button. Touches elsewhere do nothing. Before, a shot needed the same square of 3.9 mm touched twice.
- **Sumo:** the table fills the glass (`Zoom` 1.6, the units of the rules are the same); the points are on the rim, those of each player on
  their side. The two buttons dash, so that no finger is on the field; one that is held does not dash again.
- **Defuse:** bomb and manual are as round as the glass, drawn with the pixels of the panel. On the rim, the parts on the left and the
  mistakes on the right. A finger chooses a wire or a key, and a second touch presses it; the button below presses what the arrows
  chose. In Lights and Dial a finger is one of three buttons: left, middle, right. In Lights they are called Left, OK and Right, as
  in the manual of the Captain, and one that is held counts once. In the manual a tap turns the page.
- `Hal::useTapArea()` tells which part of the canvas is touched for its place, `Hal::takeTap()` gives the place in the coordinates of the
  canvas. The rules are in `hal/touch_keys.h`, tested in `tests/touch_keys_test.cpp`. The area ends with the state of the game.
- **Leave the game?:** the buttons are 102x54, as large as a finger, and the card fits in the round glass. A touch on the card out of the
  buttons does nothing; for the first 0.4 s nothing counts, because the finger may still be playing. While the other one is asked,
  touches here are thrown away.
- **Glass:** the field of Ring Pong is 1.44 times larger only when it is drawn, the squares of Sea Battle are 30 pixels instead of 25 (41 of the panel, 3.9 mm: seven do not fit larger),
  land, hills and backgrounds reach the edge.
- **Pixels:** since 0.46.0 all of them use the 466x466 of the panel, as long as they are quick enough: `docs/oled.md`.

## Protocol, version 1

ESP-NOW on channel 1, not encrypted: what travels are moves of a game, and nothing that arrives can command the device. Never
together with Wi-Fi or Bluetooth. **The files in `common/link` and the rules of the games must be the same on both devices**; whoever
changes a message increases `ProtocolVersion`, so that an older firmware says "Another version".

| Bytes | Content |
|---|---|
| 0-1 | `C`, `P` |
| 2 | version |
| 3 | type: 0 Hello, 1 Data, 2 State, 3 Alive, 4 Bye |
| 4 | game: 1 Duel, 2 Sea Battle, 3 Ring Pong, 4 Safe Heist, 5 Pet Visit, 6 Sumo, 7 Defuse |
| 5 | bit 0: this player said yes |
| 6-9 | number of the sender, another one each time, little endian |
| 10-13 | number of the receiver, 0 before it is known |
| 14 | sequence, for Data and State |
| 15 | last Data received |
| 16- | Hello: device (1 Captain, 2 StopWatch), motor. Data: 0 and round for "ready", 1 and the message of the game. State: of the game |

- Hello goes to everyone, 5 times a second. Data is sent again every 50 ms until it is answered: once and in order. State can be
  lost, and the last one counts. The host is the lower address; the seed comes from the two numbers.
- Data 2, then 1 or 0 (since 0.42.1, on the Captain since 0.38.1): paused, or going on. The version of the protocol is still 1: who does
  not know this message ignores it and goes on playing, while the one that asked stands still.

| Game | Data | State |
|---|---|---|
| Duel | draw, milliseconds (2 bytes; 65534 too early, 65533 none) | |
| Sea Battle | 1 ready; 2, cell; 3, cell, mark, ship cell, length, down | |
| Ring Pong | 1, x, y, landing, speed (each 2 bytes, 1/50); 2, balls missed | angle of the paddle |
| Safe Heist | 1, events of `safe_rules.h`, safes, score (2 bytes); 2 stop | clicks, nearness, on the number, alarm, found, seconds |
| Sumo | 1, bout, push of the dash (x, y, each 1/100); 2, bout, 1 if the host fell, points of the host, of the guest | host: bout, seconds (2 bytes, 1/20), its marble and the other one (x, y 1/50, speeds 1/20, each 2 bytes), its push, step, round trip (1/10 of a step); guest: bout, push, last step of the host |
| Spy Code | 1, the four numbers of the own code; 2, try (from 1), its four numbers, time so far (2 bytes, tenths of a second) | both the same: each one checks the tries on its own device |
| Defuse | 1, events of `defuse_rules.h`, parts done, mistakes, tenths of a second left (2 bytes) | parts done, mistakes, tenths left (2 bytes) |
| Blind Pilot | 1 light; 2 what happened: event, mines gone (3 bytes), chests, hull, time | pilot: place, speed, time, every 3 steps |
| Liar's Dice | 1 hand, count, face; 2 hand, liar | none |
| Tug of Worlds | 1 bout, world, its number, when the next one comes; 2 bout, dash; 3 bout, I was eaten; 4 bout, host won, eaten | both: bout, time, place, speed, radius, every 2 steps |
| Pet Visit | 1 and the text of the pet, 2 leaves, 3 treat, 4 ball, 5 ball together | |

## Code

- `common/link/link_session`: meeting, order, loss. Test: `tests/link_session_test.cpp`.
- `Hal::startLink()` and companions: `main/hal/hal_link.cpp` (ESP-NOW), `simu/hal/hal_link.cpp` (sockets in a common folder).
- `common/duo_game`: `DuoGameApp` does all that is around a game, `DuoGame` is the game. Only `this_device.h` and `feel.cpp` change
  from a device to another.
- Rules without display or hardware: `duel_rules`, `sea_rules`, `ring_rules`, `visit_rules`, `sumo_rules`, `defuse_rules`, `pilot_rules`, `liars_rules`, `tug_rules`, and `safe_rules` of Safe Cracker.
  Tests: `tests/duo_games_test.cpp`, `tests/pilot_rules_test.cpp`.
- Two simulators: `tools/simu_duo.sh`; `DUO_RANDOM=NUMBER` repeats the same game; by hand, open two of them: they meet in the folder of the temporary files.

## Checks in the simulator

On 2026-12-30, with this version and the Chain Captain at `e42b6ab`. "Worse radio": 20% of the packets lost and 30 ms of delay, for each
of the two.

| | Two StopWatch | StopWatch and Chain Captain |
|---|---|---|
| Duel | first rounds | a whole match to 3 points and its result, with a perfect and with a worse radio |
| Sea Battle | aiming and firing with a finger and with the buttons | shots in both directions, worse radio |
| Ring Pong | up to 4 : 2 | up to 2 : 2, the same score on both, worse radio |
| Safe Heist | one with Vibration off, warned | the Captain turns, the StopWatch listens and says stop, worse radio; also with Vibration off |
| Pet Visit | worse radio: visit, ball together, back home | the same; the other one leaves |

No match of Sea Battle, Ring Pong or Safe Heist was played to the end in the pictures: the rules up to the end are in `tests/duo_games_test.cpp`.
Pictures in `docs/ui/two-players/` (`sumo*.png`, `defuse*.png` too): StopWatch on the left, Chain Captain on the right.

Sumo and Defuse, on 2026-12-31, with 0.43.0 and the Captain at `6840e7b`:

| | Two StopWatch | StopWatch and Chain Captain |
|---|---|---|
| Sumo | a match to its result card, 3 : 0 and 0 : 3 | perfect radio: bouts up to 0 : 3 and 3 : 0; 10% lost and 60 ms late: the result card, the same score on both |
| Defuse | two bombs defused, one each role; one more with a finger only, with a mistake | 10% lost and 60 ms late: two bombs defused, one each role; bomb, manual, time and parts match |

Blind Pilot, Liar's Dice and Tug of Worlds, on 2027-01-01, with two StopWatch of 0.44.0. The Captain does not have them yet.

| | Two StopWatch |
|---|---|
| Blind Pilot | 10% lost and 60 ms late: a round to its result card and the next one with the roles exchanged; a light seen by both |
| Liar's Dice | bids, a called lie and the next hand; 10% lost and 60 ms late: hands up to 2 points, the same count on both |
| Tug of Worlds | bouts, one eaten planet and the next bout; the same places and sizes on both in the log |

A whole match to the end is in `tests/duo_games_test.cpp`: simulated players win 52 : 48 with no delay and 54 : 46 with the worst one.

## Tests on the devices

None of these is reported one by one. Both devices need their firmware; ask the user before each flash.

| Test | Passed if |
|---|---|
| First meeting, at one meter | the names appear within a few seconds, OK on both |
| Duel, five games | times that make sense, the same result on both |
| Ring Pong, three games | the ball never jumps back for more than a moment |
| Sumo, three games, then with the roles of host and guest exchanged | the marbles never jump, nobody wins because of the device; the tilt is right; the two buttons are easy to reach |
| Defuse, two bombs, one each role | the manual can be read aloud, the time is right, a finger takes the wire it wants |
| Spy Code, two games | both see the same result; the marks are understood without reading; 60 seconds for a try are enough |
| Blind Pilot, two rounds, one each role | the way can be told in time; the near mine is felt before it is hit; "up" is the same on both |
| Liar's Dice, a match | a finger takes the face it wants; a shake rolls; the two counts agree |
| Tug of Worlds, a match, then with host and guest exchanged | nobody is eaten from afar; the worlds are at the same place on both |
| Check-up after Sumo, Defuse, Blind Pilot and Tug of Worlds | frames per second, never measured |
| Safe Heist, StopWatch that listens | with the eyes closed the right number is felt; near and far clicks are told apart; else `feel.cpp` |
| Safe Heist with Vibration off | the instruction says it before the game |
| Duel, three games with the buttons and three with a finger | how many milliseconds the touch adds |
| Sea Battle, twenty shots with a finger | the aim is where it is wanted when the finger leaves, on the edges of the sea too; nothing fires by mistake |
| After each game, a swipe in the menu | it turns the page: the quick touch is off again |
| Walk away during a game | how far it goes; "Waiting for the other", then it goes on |
| Pet Visit, turn a device off while the pet is away | it is at home, on its device, with its food and fun |
| Log `HAL-LINK: started` | internal memory with the radio on: to write in `docs/size.md` |
| Home during each game, then Stay, Leave, Home again, 10 seconds without an answer | the game stands still on both and goes on from where it was; Leave closes it on both |
| Weather after a game | Wi-Fi works again |
