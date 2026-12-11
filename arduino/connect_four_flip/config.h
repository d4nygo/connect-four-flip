// =====================================================================
//  config.h  ·  Every number you might need to change, in one place
// =====================================================================
//  Pins follow the wiring plan v3 (26-27 Nov 2026, docs/03-hardware.md).
//  If you move a wire on the breadboard, change the number here too.
// =====================================================================
#pragma once

// ---- Who runs the game? ----------------------------------------------
// true  = Danny's ProtoPie prototype runs the rules, the score and the
//         flip result itself. The ESP32 only reports coins (COL||c) and
//         turns the board when the app sends FLIP||1 (then FLIP_DONE||1).
// false = the ESP32 is the referee and sends the full message list
//         (STATE, TURN, FLIP_READY, WIN, ...), see docs/04-software.md.
const bool APP_RUNS_THE_GAME = true;

// ---- Coin sensors: one wire per column (front + back sensor joined) --
//      Column:              0   1   2   3   4   5   6   (0 = left)
//      Breadboard label:  D23 D22 D21 D19 D18  D5 D15
const int COLUMN_PINS[7] = {23, 22, 21, 19, 18,  5, 15};

// ---- Flip servo -----------------------------------------------------
const int SERVO_PIN = 4;              // D4, orange servo wire

// Pulse widths for the servo's two ends. Our MG996R-type servo needs a
// wide range to really turn 180 degrees. Tune with servo_test first.
const int SERVO_MIN_US = 500;
const int SERVO_MAX_US = 2500;

// The two board positions. Tune with servo_test so that at each angle
// the board sits exactly level and the coin slots line up under the bar.
const int SIDE_A_ANGLE = 0;
const int SIDE_B_ANGLE = 180;

// How slowly the board turns: wait this long between 1-degree steps.
// 20 ms x 180 steps = 3.6 s for a full flip. Bigger = slower and gentler.
const int SERVO_STEP_MS = 20;

// ---- Timing ----------------------------------------------------------
const unsigned long COIN_LOCKOUT_MS = 400;   // ignore a column this long after a coin
const unsigned long FLIP_WARNING_MS = 2000;  // "hands off" pause before turning
const unsigned long SETTLE_MS       = 1500;  // let the coins slide down after the turn

// ---- Link to ProtoPie Connect ----------------------------------------
// Must match the baud rate chosen in ProtoPie Connect's Arduino plugin
// AND in the Arduino IDE Serial Monitor. 9600 is ProtoPie's default.
const long BAUD_RATE = 9600;
