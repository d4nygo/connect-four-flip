# 04 · Software

## Who does what

**Prototype (Danny, 2026-12-09): the app (made in ProtoPie) is played in a browser window on the same laptop that runs ProtoPie Connect**, opened with the pie's Web Browser button in Connect. No phone, no Wi-Fi. The 27 Oct phone setup below stays the option for later; the messages are identical.

```
Phone option (27 Oct plan, kept for later; the prototype now runs the app on the laptop):
 ┌──────────────┐   USB cable    ┌──────────────────┐   same Wi-Fi     ┌──────────────────┐
 │   Arduino    │ ─────────────► │ ProtoPie Connect │ ───────────────► │ ProtoPie Player  │
 │ (the brain)  │ ◄───────────── │ (on a PC, hidden │ ◄─────────────── │ on the phone     │
 └──────────────┘   serial text  │  bridge only)    │                  │ (the screen)     │
                                 └──────────────────┘                  └──────────────────┘
Final product idea:
 Arduino ◄── serial ──► Bluetooth module (HC-05 / HM-10) ◄── Bluetooth ──► phone app
```

Why a PC is still in the prototype: as far as we know, a ProtoPie prototype can't talk to Bluetooth or the Arduino directly; it talks to ProtoPie Connect, which runs on a computer. The course template's own example does the same ("for the prototype Arduino will be connected to the pc"). The PC sits out of sight; players only touch the phone. **Check with the professor** whether a phone-only setup is possible; if it is, update this section.

- **Arduino = the brain and the referee.** It owns the board state, the rules, the pattern check, the flip and the score. One source of truth means the screen can never disagree with the physical board.
- **ProtoPie (on the phone) = the face.** Showing the random pattern, the grid live, whose turn, the Flip / Skip choice, the flip animation, the winner and the scoreboard. It mostly reacts to messages.
- **ProtoPie Connect** (free desktop app from ProtoPie) passes messages between the Arduino's USB serial port and the ProtoPie prototype running on the phone. The messages stay the same if we later switch to a Bluetooth module, because it is also a serial text link.

## The code (written 9 Dec 2026)

Firmware for the ESP32 DevKit V1 in `arduino/` (Arduino IDE, board "ESP32 Dev Module", library ESP32Servo). **Tested on a computer (122 checks, both modes); compiles and plays on our real ESP32 via the Serial Monitor (Danny, 9 Dec, step 2). Sensors, servo and ProtoPie link not tested yet.** Readable step-by-step walkthrough with a message simulator: "Connect Four Flip: code walkthrough" (https://claude.ai/artifact/745LirqfEUAaehR2e2o7L1).

| File | What it is |
|---|---|
| `arduino/connect_four_flip/connect_four_flip.ino` | The game: sensors, phases, messages, flip motion. Upload this. |
| `arduino/connect_four_flip/config.h` | Pins (wiring plan v3), servo angles and pulses, timings, baud rate. The file to tune. |
| `arduino/connect_four_flip/rules.h` | The rules only (drop, 4 in a row, patterns, flip, board text). No hardware. |
| `arduino/sensor_test/sensor_test.ino` | Counts coins per column (milestone M1). |
| `arduino/servo_test/servo_test.ino` | Type an angle, the servo moves slowly: find SIDE_A / SIDE_B angles. |
| `arduino/tests/` | Computer tests: `test_rules.cpp`, and `test_game.cpp` which runs the real .ino on a fake ESP32. See its README. |

How it works:

- **Link:** USB cable → ProtoPie Connect's **Arduino plugin** (port of the ESP32, **9600 baud**) → the app in a browser window on the same laptop. Chosen over Wi-Fi on the ESP32: no network setup, same cable that powers the ESP32, testable with the Serial Monitor, and ProtoPie's docs say the plugin works with any serial board including the ESP32. Incoming messages end at `\n`, `\r`, `\0` (Connect 1.9+) or a 50 ms pause.
- **Phases:** waiting for start → playing → choosing Flip/Skip → flipping → game over. Coins outside "playing" give `ERROR`.
- **Sensors:** each column pin has an interrupt on the falling edge (a magnet passed); a column is ignored for 400 ms after a coin (two sensors per column, wobble).
- **Order after a coin:** `DROP`, `STATE`, then win (+3) → draw (+1 each) → pattern (only if the flip is unused) → next turn. Same order as docs/02-game-rules.md.
- **Flip:** `FLIP||1` → `FLIP_START`, 2 s "hands off", servo turns 1° per 20 ms (3.6 s), 1.5 s settle, the grid is reversed per column in memory, `FLIP_DONE`, `FLIP_RESULT`, then `FLIP_WIN` (+5) or `TURN` (play on, no more flips). Gates are by hand: pressing FLIP means "top gate closed".
- **Board side** (0 = SIDE_A_ANGLE, 1 = SIDE_B_ANGLE) is saved in the ESP32's flash, so a restart (which happens whenever Connect opens the port) never swings the board.
- **Skip** (`FLIP||0`): next player, the flip stays available.

## Prototype mode (default since 9 Dec 2026): the app runs the rules

Danny's ProtoPie prototype (pie "FLIP — Four in a Row": scenes Start, Choose pattern, Game, Result) already computes the board (`PC`, 42 characters, 6 per column), turn, pattern, flip result and score itself. With `APP_RUNS_THE_GAME = true` in `config.h` the ESP32 only:

| Message | Direction | Meaning |
|---|---|---|
| `READY||1` | ESP32 → app | started (also answers `SYNC||1`) |
| `COL||0`–`6` | ESP32 → app | a coin passed that column (0 = left). The pie's Game scene has Receive `COL` → variable `col` |
| `FLIP||1` | app → ESP32 | turn the board (2 s warning, 3.6 s turn, 1.5 s settle); `FLIP||0` ignored |
| `FLIP_START||1`, `FLIP_DONE||1` | ESP32 → app | turn started / finished |
| `SIMDROP||c` | test → ESP32 | answers `COL||c` |

Changes in the pie: Receive `COL` channel → ProtoPie Connect/Studio; Tap on "Button · Flip" (inside its ready = 1, postflip = 0 condition) → add Send `FLIP` value 1 on the Connect channel. Optional: Receive `READY`, Receive `FLIP_DONE`.

## Message protocol, referee mode (ESP32 ↔ ProtoPie, `APP_RUNS_THE_GAME = false`)

ProtoPie Connect reads and writes **one line per message** in the form `MESSAGE||VALUE` (checked against ProtoPie's Arduino plugin docs, Dec 2026). If you add or change a message, change this table, the firmware and the app together.

**ESP32 → app**

| Message | Value | Meaning |
|---|---|---|
| `READY` | `1` | ESP32 started (also each time ProtoPie Connect opens the port) |
| `PHASE` | `start` | No game running (sent at start-up and on `SYNC`) |
| `STATE` | 42 digits, top row first, `0` empty, `1` red, `2` yellow | Full board, redraw the grid. Store in a **Text** variable |
| `DROP` | `0`–`41` | Hole that just got a coin (same numbering as `STATE`: 0 top-left, 41 bottom-right) |
| `TURN` | `1` or `2` | Whose turn |
| `PATTERN_OK` | `0` box, `1` T, `2` L, `3` flat L, `4` zigzag | The pattern the board will check |
| `FLIP_READY` | player who made the pattern | Show the animation and Flip / Skip |
| `FLIP_START` | flipper | Board turns in 2 s: "hands off" + animation |
| `FLIP_DONE` | 42 digits | Board after the flip |
| `FLIP_RESULT` | `0` nobody, `1` only flipper, `2` only other, `3` both | Lines after the flip; picks the result screen |
| `WIN` / `FLIP_WIN` | `1` or `2` | Game over: normal win (+3) / win after a flip (+5) |
| `DRAW` | `1` | Board full (+1 each) |
| `SCORE1`, `SCORE2` | number | Scores (split because ProtoPie can't easily split "3,5") |
| `ERROR` | `press_start`, `wait`, `column_full`, `game_running`, `bad_pattern`, `bad_column`, `no_flip_now`, `unknown_message` | Something not allowed |

**App → ESP32**

| Message | Value | Meaning |
|---|---|---|
| `PATTERN` | `0`–`4` | Pattern chosen on the app (Random resolved on the app with `randomInt(0, 4)`); send before `NEWGAME`. Refused during a game |
| `NEWGAME` | `1` | Empty board in memory (players empty the real one by hand), red starts, flip available |
| `FLIP` | `1` flip / `0` skip | The player's choice after `FLIP_READY` |
| `RESET_SCORE` | `1` | Scores back to 0 |
| `SYNC` | `1` | App opened: resend board, pattern, scores, turn |
| `SIMDROP` | `0`–`6` | **Testing:** pretend a coin was dropped, no sensors needed |

`SIMDROP` lets the GUI person build and test the entire game from the Arduino Serial Monitor or ProtoPie before the hardware exists.

## GUI in ProtoPie (summary; full screen-by-screen guide: https://claude.ai/artifact/QiBDv6HRvSRfDg1CVRqKBB)

- One scene, one container per screen (start, choose pattern, game, flip, result), shown and hidden. Receive triggers only listen in their own scene.
- Receive trigger: channel **ProtoPie Connect/Studio**, message name exactly as above, "Assign to variable". Send response: same channel, name, value.
- Variables: `screen`, `mode` (Text: which screen / which part of the game screen), `board` (Text), `turn`, `pattern`, `flipper`, `flipResult`, `flipUsed`, `winner`, `score1`, `score2` (Number), `error` (Text).
- Screen switching: Assign `screen`; one Detect trigger on `screen` moves each container to x 0 or x 400 (off-screen layers can't catch taps). On/off without "if": opacity formulas like `(2 - turn) * 100`, `max(0, 1 - abs(pattern - K)) * 100`.
- Grid: two coin layers per hole, red `rK` under yellow `yK` (K = 0…41 from the top-left). Detect trigger on `board` → Opacity responses: red `min(number(right(left(board, K+1), 1)), 1) * 100`, yellow `max(number(right(left(board, K+1), 1)) - 1, 0) * 100`.
- Screens follow Danny's prototype (`Play_FLIP.html`): Start sends `SYNC`; Start game sends `PATTERN` then `NEWGAME`; `FLIP_READY` shows Flip/Skip with "close the top gate, then press FLIP"; `FLIP_RESULT` 3 → "both made four" screen.
