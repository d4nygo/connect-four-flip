// Runs the REAL firmware (connect_four_flip.ino) on a computer, with a
// pretend ESP32 (stubs/), and plays games through the messages.
#include "stubs/fake_arduino.h"
#include "check.h"
#include "../connect_four_flip/connect_four_flip.ino"

// The app sends a message; the firmware reads it in loop().
static std::vector<std::string> app(const std::string& text) {
  Serial.out.clear();
  Serial.input += text;
  loop();
  fakeNow += 60; loop();      // let the 50 ms "pause = end" rule fire if needed
  return Serial.out;
}
static bool has(const std::vector<std::string>& v, const std::string& s) {
  for (auto& x : v) if (x == s) return true;
  return false;
}
static void show(const std::vector<std::string>& v) {
  for (auto& x : v) std::printf("   %s\n", x.c_str());
}
static void setPicture(const char* rows[6]) {
  for (int i = 0; i < 6; i++) for (int c = 0; c < 7; c++) {
    char ch = rows[i][c]; board[5 - i][c] = ch == 'R' ? RED : ch == 'Y' ? YELLOW : EMPTY; }
}

int main() {
  // ---- PROTOTYPE MODE (Danny's ProtoPie app runs the rules)
  appRunsTheGame = true;
  setup();
  { auto p = Serial.out;
    CHECK(p.size() == 1 && p[0] == "READY||1"); }
  { auto p = app("SIMDROP||3\n"); CHECK(p.size() == 1 && p[0] == "COL||3"); }
  fakeNow += 1000; Serial.out.clear();
  fakeMagnetPasses(15); loop();                        // D15 = column 6
  CHECK(Serial.out.size() == 1 && Serial.out[0] == "COL||6");
  { auto p = app("COL||2\n"); CHECK(p.empty()); }      // app's own message: ignored
  { auto p = app("NEWGAME||1\n"); CHECK(p.empty()); }
  { auto p = app("FLIP||0\n"); CHECK(p.empty()); }     // skip: nothing moves
  { int sideBefore = fakeFlash.count("side") ? fakeFlash["side"] : 0;
    unsigned long t0 = fakeNow;
    auto p = app("FLIP||1\n");
    CHECK(p.size() == 2 && p[0] == "FLIP_START||1" && p[1] == "FLIP_DONE||1");
    CHECK(fakeFlash["side"] == 1 - sideBefore);
    CHECK(fakeNow - t0 >= FLIP_WARNING_MS + 180 * SERVO_STEP_MS + SETTLE_MS);
    p = app("FLIP||1\n");                               // and back again
    CHECK(fakeFlash["side"] == sideBefore); }
  { auto p = app("SIMDROP||9\n"); CHECK(p.size() == 1 && p[0] == "ERROR||bad_column"); }
  { auto p = app("SYNC||1\n"); CHECK(p.size() == 1 && p[0] == "READY||1"); }

  // ---- REFEREE MODE (the ESP32 runs the rules): everything below
  appRunsTheGame = false;
  fakeFlash.clear();
  flipServo.angles.clear();
  clearBoard(board); phase = WAITING_FOR_START; pattern = 0; score[1] = score[2] = 0;
  // ---- switch on
  setup();
  auto o = Serial.out;
  CHECK(o.size() >= 6);
  CHECK(o[0] == "READY||1");
  CHECK(has(o, "STATE||000000000000000000000000000000000000000000"));
  CHECK(has(o, "PATTERN_OK||0") && has(o, "SCORE1||0") && has(o, "PHASE||start"));
  CHECK(flipServo.angles.back() == SIDE_A_ANGLE);

  // ---- coin before a game
  o = app("SIMDROP||3\n");  CHECK(has(o, "ERROR||press_start"));
  o = app("HELLO||1\n");    CHECK(has(o, "ERROR||unknown_message"));
  o = app("PATTERN||9\n");  CHECK(has(o, "ERROR||bad_pattern"));
  o = app("FLIP||1\n");     CHECK(has(o, "ERROR||no_flip_now"));

  // ---- choose L, start (ProtoPie Connect style: ends with \0, no newline)
  o = app(std::string("PATTERN||2") + '\0');  CHECK(has(o, "PATTERN_OK||2"));
  o = app("NEWGAME||1");                        // no end mark at all: pause rule
  CHECK(has(o, "TURN||1") && has(o, "PATTERN_OK||2"));
  o = app("PATTERN||0\r\n"); CHECK(has(o, "ERROR||game_running")); CHECK(pattern == 2);

  // ---- red wins vertically: R0 Y1 R0 Y1 R0 Y1 R0
  int cols[] = {0, 1, 0, 1, 0, 1};
  for (int c : cols) app("SIMDROP||" + std::to_string(c) + "\n");
  o = app("SIMDROP||0\n");
  CHECK(has(o, "DROP||14"));        // row 3, col 0 -> (5-3)*7+0 = 14
  CHECK(has(o, "WIN||1") && has(o, "SCORE1||3") && has(o, "SCORE2||0"));
  CHECK(phase == GAME_OVER);
  o = app("SIMDROP||4\n"); CHECK(has(o, "ERROR||press_start"));

  // ---- pattern made, Skip, then made again, Flip, nobody has a line
  o = app("PATTERN||0\n"); CHECK(has(o, "PATTERN_OK||0"));
  o = app("NEWGAME||1\n"); CHECK(has(o, "TURN||1"));
  // R0 Y6 R1 Y5 R0 Y3 R1 -> red box at cols 0-1, rows 0-1
  int g2[] = {0, 6, 1, 5, 0, 3};
  for (int c : g2) app("SIMDROP||" + std::to_string(c) + "\n");
  o = app("SIMDROP||1\n");
  CHECK(has(o, "FLIP_READY||1")); CHECK(phase == CHOOSING_FLIP);
  o = app("SIMDROP||2\n"); CHECK(has(o, "ERROR||wait"));   // coin while choosing
  o = app("FLIP||0\n");    CHECK(has(o, "TURN||2"));       // skip
  CHECK(!flipUsed && phase == PLAYING);
  // Y6, R2 (row0), Y6, R2 (row1) -> red box cols 1-2 rows 0-1 (with col1)
  app("SIMDROP||6\n"); app("SIMDROP||2\n"); app("SIMDROP||6\n");
  o = app("SIMDROP||2\n");
  CHECK(has(o, "FLIP_READY||1"));
  size_t anglesBefore = flipServo.angles.size();
  unsigned long t0 = fakeNow;
  o = app("FLIP||1\n");
  show(o);
  CHECK(o.size() >= 3 && o[0] == "FLIP_START||1");
  CHECK(flipUsed);
  CHECK(flipServo.angles.size() - anglesBefore >= 180);
  CHECK(flipServo.angles.back() == SIDE_B_ANGLE);
  CHECK(fakeFlash["side"] == 1);
  CHECK(fakeNow - t0 >= FLIP_WARNING_MS + 180 * SERVO_STEP_MS + SETTLE_MS);
  CHECK(has(o, "FLIP_RESULT||0") && has(o, "TURN||2"));
  // red made the box again later: no second flip
  // (board now flipped; just check that a further pattern doesn't offer one)
  CHECK(phase == PLAYING);

  // ---- flip result "both have a line" -> the player who did NOT flip wins
  o = app("NEWGAME||1\n");
  { const char* before[6] = {".......",".......",".......","RRR....","YYYR...","YYRY..."};
    setPicture(before); }
  phase = CHOOSING_FLIP; flipper = YELLOW; turn = YELLOW;
  o = app("FLIP||1\n");
  show(o);
  CHECK(has(o, "FLIP_DONE||" + std::string(21, '0') + "221000022220001111000"));
  CHECK(has(o, "FLIP_RESULT||3") && has(o, "FLIP_WIN||1") && has(o, "SCORE1||8"));
  CHECK(fakeFlash["side"] == 0 && flipServo.angles.back() == SIDE_A_ANGLE);

  // ---- only the flipper has a line -> flipper wins +5; only the other -> other wins
  const char* oneSide[6] = {".......",".......",".......",".......","RRR....","YYYR..."};
  o = app("NEWGAME||1\n"); setPicture(oneSide);
  phase = CHOOSING_FLIP; flipper = RED; turn = RED;
  int before1 = score[RED];
  o = app("FLIP||1\n");
  CHECK(has(o, "FLIP_RESULT||1") && has(o, "FLIP_WIN||1") && score[RED] == before1 + 5);
  o = app("NEWGAME||1\n"); setPicture(oneSide);
  phase = CHOOSING_FLIP; flipper = YELLOW; turn = YELLOW;
  before1 = score[RED];
  o = app("FLIP||1\n");
  CHECK(has(o, "FLIP_RESULT||2") && has(o, "FLIP_WIN||1") && score[RED] == before1 + 5);

  // ---- the walkthrough page's "flip example" gives the same messages here
  o = app("PATTERN||1\n"); o = app("NEWGAME||1\n");
  { int ex[] = {1, 1, 4, 2, 2, 2, 3, 0, 3, 3};
    for (int c : ex) app("SIMDROP||" + std::to_string(c) + "\n"); }
  o = app("SIMDROP||4\n");
  CHECK(has(o, "STATE||000000000000000000000002200002111002121100") && has(o, "FLIP_READY||1"));
  int y0 = score[YELLOW];
  o = app("FLIP||1\n");
  CHECK(has(o, "FLIP_DONE||000000000000000000000002100001111002222100"));
  CHECK(has(o, "FLIP_RESULT||3") && has(o, "FLIP_WIN||2") && score[YELLOW] == y0 + 5);

  // ---- draw
  o = app("NEWGAME||1\n");
  { const char* p[6] = {".YRYRYR","RYRYRYR","YRYRYRY","YRYRYRY","RYRYRYR","RYRYRYR"};
    setPicture(p); }
  flipUsed = true; turn = RED;
  o = app("SIMDROP||0\n");
  int s1 = score[RED], s2 = score[YELLOW];
  CHECK(has(o, "DRAW||1"));
  CHECK(has(o, "SCORE1||" + std::to_string(s1)) && has(o, "SCORE2||" + std::to_string(s2)));
  o = app("RESET_SCORE||1\n"); CHECK(has(o, "SCORE1||0") && has(o, "SCORE2||0"));

  // ---- column full: fill column 3 with alternating coins, no lines
  o = app("NEWGAME||1\n");
  for (int i = 0; i < 6; i++) app("SIMDROP||3\n");
  o = app("SIMDROP||3\n");
  CHECK(has(o, "ERROR||column_full") && turn == RED);

  // ---- real sensors: magnet on D23 = column 0, lockout against double counts
  o = app("NEWGAME||1\n");
  Serial.out.clear();
  fakeNow += 1000;
  fakeMagnetPasses(23); loop();
  CHECK(has(Serial.out, "DROP||35"));          // bottom-left hole
  Serial.out.clear();
  fakeNow += 100; fakeMagnetPasses(23); loop(); // same coin, second sensor
  CHECK(Serial.out.empty());
  fakeNow += 400; fakeMagnetPasses(23); loop(); // a real second coin
  CHECK(has(Serial.out, "DROP||28") && has(Serial.out, "TURN||1"));
  Serial.out.clear();
  fakeMagnetPasses(15); loop();                 // D15 = column 6
  CHECK(has(Serial.out, "DROP||41"));

  // ---- SYNC resends the situation
  o = app("SYNC||1\n");
  CHECK(has(o, "TURN||2") && o[0].rfind("STATE||", 0) == 0);

  // ---- restart remembers which way up the board is
  fakeFlash["side"] = 1;
  flipServo.angles.clear();
  setup();
  CHECK(flipServo.angles.size() == 1 && flipServo.angles[0] == SIDE_B_ANGLE);

  return finish("game");
}
