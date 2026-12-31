# Games for two devices

Made for the Chain Captain in its 0.38.0 (`mirtill000/cap-chain`, `e42b6ab`), here since 0.39.0. Two Capitanos play together without a
network: Chain Captain and StopWatch, or two equal ones. In Games, **Two Players**.
Status: compiled; seen in the simulator between two StopWatch and between a StopWatch and a
Chain Captain. **The radio and the motor were never tried on the devices.** How they were chosen: `docs/two-devices.md`.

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
| **Sea Battle** (W3) | 7x7 sea, ships of 4, 3, 2 and 2 that never touch; who hits shoots again | arrows for another fleet; tap the square, tap again to fire, or column, OK, row, OK |
| **Ring Pong** (W12) | a round field, everyone defends the nearer half; the first to five points | turn the device |
| **Safe Heist** (W8) | one turns the dial of Safe Cracker without hints, the other one feels the clicks and says stop | turn, OK; OK says stop |
| **Pet Visit** (W11) | the pet goes to the other device; treats and ball, better together | arrows and OK |

- **Duel:** each device measures its own player from when its display shows the star. The radio only carries the results.
- **Ring Pong:** each device decides only what happens in its half and tells the other one: a slow radio delays a ball, never takes
  it away. The paddles shrink and the ball speeds up while a rally lasts.
- **Safe Heist:** who has a motor listens; two equal devices take turns. Without a motor the clicks are light, rings and sound.
- **Pet Visit:** the pet at home stays saved, and gets what happens to the copy that travels. When the link breaks everybody is at
  home: nothing is lost or doubled. An egg can only host.

## On the StopWatch

Only what is around the rules changes. `common/link`, the `*_rules` files and the messages are the same as on the Chain Captain.

- **Feeling:** `feel.cpp` uses the motor, that is only on or off: a stronger pulse is a longer one, from 20 to 200 ms. Below a tenth
  of the strength nothing is felt, and a weak pulse does not cut a strong one short. Off in Settings, Sound, Vibration.
- **Safe Heist:** with a Chain Captain the StopWatch always listens, and the clicks are only felt: every ring on the display is the same.
  When Vibration is off the instruction says it, and where to turn it on, also to who will listen only in the next round.
- **Touch:** in Duel, Ring Pong and Safe Heist a finger counts at once, without swipes, only while they are played
  (`GameInfo::quick`). Duel suggests the two buttons: the touch chip is read less often and answers later.
- **Sea Battle:** a touch on the sea aims at that square, a second one on the same square fires; between the two the arrows still
  change the row and OK fires. Swipes and the parts outside of the sea are buttons as always.
- `Hal::useTapArea()` tells which part of the canvas is touched for its place, `Hal::takeTap()` gives the place in the coordinates of the
  canvas. The rules are in `hal/touch_keys.h`, tested in `tests/touch_keys_test.cpp`. The area ends with the state of the game.
- **Leave the game?:** the buttons are 102x54, as large as a finger, and the card fits in the round glass. A touch on the card out of the
  buttons does nothing; for the first 0.4 s nothing counts, because the finger may still be playing. While the other one is asked,
  touches here are thrown away.
- **Glass:** the field of Ring Pong is 1.44 times larger only when it is drawn, the squares of Sea Battle are 30 pixels instead of 25,
  land, hills and backgrounds reach the edge.

## Protocol, version 1

ESP-NOW on channel 1, not encrypted: what travels are moves of a game, and nothing that arrives can command the device. Never
together with Wi-Fi or Bluetooth. **The files in `common/link` and the rules of the games must be the same on both devices**; whoever
changes a message increases `ProtocolVersion`, so that an older firmware says "Another version".

| Bytes | Content |
|---|---|
| 0-1 | `C`, `P` |
| 2 | version |
| 3 | type: 0 Hello, 1 Data, 2 State, 3 Alive, 4 Bye |
| 4 | game: 1 Duel, 2 Sea Battle, 3 Ring Pong, 4 Safe Heist, 5 Pet Visit |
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
| Pet Visit | 1 and the text of the pet, 2 leaves, 3 treat, 4 ball, 5 ball together | |

## Code

- `common/link/link_session`: meeting, order, loss. Test: `tests/link_session_test.cpp`.
- `Hal::startLink()` and companions: `main/hal/hal_link.cpp` (ESP-NOW), `simu/hal/hal_link.cpp` (sockets in a common folder).
- `common/duo_game`: `DuoGameApp` does all that is around a game, `DuoGame` is the game. Only `this_device.h` and `feel.cpp` change
  from a device to another.
- Rules without display or hardware: `duel_rules`, `sea_rules`, `ring_rules`, `visit_rules`, and `safe_rules` of Safe Cracker.
  Test: `tests/duo_games_test.cpp`.
- Two simulators: `tools/simu_duo.sh`; by hand, open two of them: they meet in the folder of the temporary files.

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
Pictures in `docs/ui/two-players/`: StopWatch on the left, Chain Captain on the right.

## Tests on the devices

None of them is done. Both devices need their firmware; ask the user before each flash.

| Test | Passed if |
|---|---|
| First meeting, at one meter | the names appear within a few seconds, OK on both |
| Duel, five games | times that make sense, the same result on both |
| Ring Pong, three games | the ball never jumps back for more than a moment |
| Safe Heist, StopWatch that listens | with the eyes closed the right number is felt; near and far clicks are told apart; else `feel.cpp` |
| Safe Heist with Vibration off | the instruction says it before the game |
| Duel, three games with the buttons and three with a finger | how many milliseconds the touch adds |
| Sea Battle with a finger | the square under the finger is the chosen one, on the edges of the sea too |
| After each game, a swipe in the menu | it turns the page: the quick touch is off again |
| Walk away during a game | how far it goes; "Waiting for the other", then it goes on |
| Pet Visit, turn a device off while the pet is away | it is at home, on its device, with its food and fun |
| Log `HAL-LINK: started` | internal memory with the radio on: to write in `docs/size.md` |
| Home during each game, then Stay, Leave, Home again, 10 seconds without an answer | the game stands still on both and goes on from where it was; Leave closes it on both |
| Weather after a game | Wi-Fi works again |
