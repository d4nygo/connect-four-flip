# Tests (run on a computer, no ESP32 needed)

- `test_rules.cpp` checks `rules.h`: gravity, 4 in a row, every flip pattern (as drawn, mirrored, never turned), the flip, the board text.
- `test_game.cpp` runs the real `connect_four_flip.ino` on a pretend ESP32 (`stubs/`) and plays games through the ProtoPie messages: start, win, draw, Flip, Skip, the winner-after-flip rule, sensors and their 400 ms lockout, restart.

Run from this folder (needs `g++`, e.g. on Mac: Xcode command line tools):

```
g++ -std=c++11 -o test_rules test_rules.cpp && ./test_rules
g++ -std=c++11 -Istubs -include stubs/fake_arduino.h -x c++ -o test_game test_game.cpp && ./test_game
```

Both must end with `0 failed`. Run them after any change to the rules or the firmware.
These tests prove the logic; they do not prove the hardware works (untested on hardware).
