# Connect Four Flip

A physical Connect Four board with an Arduino, motors and a ProtoPie phone app. Two players take turns, and the app shows the board live. Build the 4-coin pattern shown on screen and a **Flip** button lights up on the app: press it and the **whole board flips over**, the coins fall the other way, and surprise lines decide the winner.

University project · Hardware and Software Technologies for Design · team of 3.

## Start here

| If you want to… | Read |
|---|---|
| understand the assignment | [docs/01-brief.md](docs/01-brief.md) |
| know the rules (pattern, flip or skip, scoring, who wins) | [docs/02-game-rules.md](docs/02-game-rules.md) |
| build the board, buy parts, wire it | [docs/03-hardware.md](docs/03-hardware.md) |
| understand the code and the Arduino ↔ ProtoPie messages | [docs/04-software.md](docs/04-software.md) |
| learn from zero, step by step | [docs/05-learning-path.md](docs/05-learning-path.md) |
| work together and keep the context updated | [docs/06-collaboration.md](docs/06-collaboration.md) |
| see the presentation plan, personas and block diagram | [docs/07-presentation.md](docs/07-presentation.md) |
| see what happened when, open questions, and where our boards live | [docs/08-timeline.md](docs/08-timeline.md) |
| see what's decided / what's next | [DECISIONS.md](DECISIONS.md) · [TASKS.md](TASKS.md) |
| set up your AI agent | [CLAUDE.md](CLAUDE.md) (agents read it automatically) |

## Repo layout

```
CLAUDE.md               instructions for everyone's AI agent
DECISIONS.md            what we decided and why (newest first)
TASKS.md                who's doing what, open questions, lessons learned
docs/                   brief, rules, hardware, software, learning path, collaboration
  archive/              earlier research (game comparison)
  assets/               assignment screenshots, photos, diagrams
gui/                    ProtoPie files (add yours here)
arduino/                ESP32 firmware, hardware test sketches, computer tests
```

## Status

Context and design done. ESP32 firmware written 9 Dec 2026 (tested on a computer, untested on hardware); hardware being built. See [TASKS.md](TASKS.md).
