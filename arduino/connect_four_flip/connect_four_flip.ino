// =====================================================================
//  Connect Four Flip  ·  ESP32 firmware (the brain of the board)
// =====================================================================
//  Board: LAFVIN ESP32 DevKit V1 (30 pins). In the Arduino IDE choose
//         Tools > Board > esp32 > "ESP32 Dev Module".
//  Needs: the "ESP32Servo" library (Sketch > Include Library > Manage
//         Libraries, search ESP32Servo, Install).
//
//  What it does
//   - reads the 7 coin sensors (Hall sensors + magnets in the coins)
//   - keeps the board, the turn, the flip pattern and the score
//   - checks the rules (rules.h): 4 in a row, draw, flip pattern
//   - turns the board with the servo when the player chooses Flip
//   - talks to the phone app through ProtoPie Connect over the USB cable
//
//  Messages are text lines like  TURN||2  (name || value).
//  The full list is in docs/04-software.md and in the walkthrough page.
//
//  Two ways to run (config.h, APP_RUNS_THE_GAME):
//   true  -> "prototype mode" for Danny's ProtoPie app, which has the
//            rules built in: a coin sends COL||c (column 0-6), FLIP||1
//            turns the board and answers FLIP_DONE||1. Nothing else.
//   false -> "referee mode": the ESP32 runs the rules (rest of this file).
//
//  You can play the whole game WITHOUT sensors: open the Serial Monitor
//  (9600 baud, "Newline") and type for example  NEWGAME||1  then
//  SIMDROP||3  to pretend a coin went into column 3.
//
//  Status: tested on a computer with a fake ESP32 (arduino/tests);
//          untested on hardware.
// =====================================================================

#include <ESP32Servo.h>     // servo control for the ESP32
#include <Preferences.h>    // small memory that survives a restart
#include "config.h"         // pins and timings
#include "rules.h"          // the game rules

// ---------------------------------------------------------------------
//  The game's memory
// ---------------------------------------------------------------------
enum Phase {
  WAITING_FOR_START,   // switched on, no game yet: waiting for NEWGAME
  PLAYING,             // waiting for a coin
  CHOOSING_FLIP,       // pattern made: waiting for FLIP||1 or FLIP||0
  FLIPPING,            // the board is turning
  GAME_OVER            // someone won or it's a draw: waiting for NEWGAME
};

Board board;                  // the 6 x 7 grid (see rules.h)
Phase phase = WAITING_FOR_START;
int turn = RED;               // whose turn: 1 red, 2 yellow
int pattern = 0;              // chosen flip pattern, 0..4 (0 = BOX until chosen)
bool flipUsed = false;        // one flip per game
int flipper = 0;              // who made the pattern (and maybe flips)
int score[3] = {0, 0, 0};     // score[1] = red, score[2] = yellow

bool appRunsTheGame = APP_RUNS_THE_GAME;   // see config.h

Servo flipServo;
Preferences memory;
int boardSide = 0;            // 0 = board at SIDE_A_ANGLE, 1 = at SIDE_B_ANGLE

// Set by the sensors (see onCoin below), read by loop()
volatile bool coinSeen[COLS] = {false, false, false, false, false, false, false};
unsigned long lastCoinTime[COLS] = {0, 0, 0, 0, 0, 0, 0};

// Text arriving from ProtoPie Connect, collected one letter at a time
char incoming[64];
int incomingLength = 0;
unsigned long lastLetterTime = 0;

// The functions below, listed so the order in the file doesn't matter
void send(const char* name, const char* value);
void send(const char* name, int value);
void sendBoard(const char* name);
void sendScores();
void sendEverything();
void handleCoin(int col);
void handleMessage(const char* name, const char* valueText);
void readMessages();
void finishMessage();
void startNewGame();
void doFlip();
void doFlipMotion();
void handleMessagePrototypeMode(const char* name, int value);
void moveServoSlowly(int fromAngle, int toAngle);
int angleForSide(int side);

// ---------------------------------------------------------------------
//  Sensor "doorbell": the ESP32 runs this by itself the instant a
//  column's wire goes from HIGH to LOW (a magnet passed a sensor).
//  It must be tiny and quick, so it only writes down "column X rang".
// ---------------------------------------------------------------------
void IRAM_ATTR onCoin(void* columnNumber) {
  coinSeen[(int)(intptr_t)columnNumber] = true;
}

// ---------------------------------------------------------------------
//  setup(): runs once when the ESP32 starts (or restarts)
// ---------------------------------------------------------------------
void setup() {
  Serial.begin(BAUD_RATE);

  // Sensors: built-in pull-up keeps the wire HIGH; a magnet pulls it LOW.
  for (int c = 0; c < COLS; c++) {
    pinMode(COLUMN_PINS[c], INPUT_PULLUP);
    attachInterruptArg(digitalPinToInterrupt(COLUMN_PINS[c]), onCoin,
                       (void*)(intptr_t)c, FALLING);
  }

  // Remember which way up the board was before a restart, so the servo
  // doesn't suddenly swing the board round when the ESP32 switches on.
  memory.begin("flipboard", false);
  boardSide = memory.getInt("side", 0);

  flipServo.setPeriodHertz(50);                        // standard servo signal
  flipServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  flipServo.write(angleForSide(boardSide));            // hold where it is

  clearBoard(board);
  send("READY", 1);
  if (!appRunsTheGame) sendEverything();
}

// ---------------------------------------------------------------------
//  loop(): runs over and over, thousands of times a second
// ---------------------------------------------------------------------
void loop() {
  readMessages();   // anything from the app?

  for (int c = 0; c < COLS; c++) {
    if (coinSeen[c]) {
      coinSeen[c] = false;
      unsigned long now = millis();
      // A coin can wobble past the sensor twice, and both sensors of a
      // column may react: count only the first signal in COIN_LOCKOUT_MS.
      if (now - lastCoinTime[c] > COIN_LOCKOUT_MS) {
        lastCoinTime[c] = now;
        handleCoin(c);
      }
    }
  }
}

// ---------------------------------------------------------------------
//  A coin went into column `col` (from a sensor, or SIMDROP for tests)
//  Order of checks from docs/02-game-rules.md: win, draw, pattern, next.
// ---------------------------------------------------------------------
void handleCoin(int col) {
  if (appRunsTheGame) {
    // Prototype mode: just tell the app which column got a coin.
    // The app's own rules decide the row, the turn, wins and the pattern.
    send("COL", col);
    return;
  }
  if (phase == WAITING_FOR_START || phase == GAME_OVER) {
    send("ERROR", "press_start");      // no game running
    return;
  }
  if (phase != PLAYING) {
    send("ERROR", "wait");             // choosing Flip/Skip, or flipping
    return;
  }

  int row = dropCoin(board, col, turn);
  if (row < 0) {
    send("ERROR", "column_full");
    return;
  }

  send("DROP", holeNumber(row, col));  // which hole just got a coin
  sendBoard("STATE");                  // the whole board, to redraw

  // 1. Normal win
  if (makesLine(board, row, col)) {
    score[turn] += 3;
    phase = GAME_OVER;
    send("WIN", turn);
    sendScores();
    return;
  }

  // 2. Draw (board full)
  if (isFull(board)) {
    score[RED] += 1;
    score[YELLOW] += 1;
    phase = GAME_OVER;
    send("DRAW", 1);
    sendScores();
    return;
  }

  // 3. Flip pattern (only if this game's one flip is still available)
  if (!flipUsed && patternMade(board, row, col, pattern)) {
    flipper = turn;
    phase = CHOOSING_FLIP;
    send("FLIP_READY", flipper);       // app: animation + Flip / Skip
    return;
  }

  // 4. Next player
  turn = otherPlayer(turn);
  send("TURN", turn);
}

// ---------------------------------------------------------------------
//  The player chose FLIP: warn, turn the board, apply the rules
// ---------------------------------------------------------------------
void doFlip() {
  phase = FLIPPING;
  flipUsed = true;
  send("FLIP_START", flipper);         // app: "hands off" + animation
  doFlipMotion();

  // The real coins have reversed in every column: do the same in memory.
  flipBoard(board);
  sendBoard("FLIP_DONE");

  // Who wins after a flip (docs/02-game-rules.md, "THE RULE")
  int other = otherPlayer(flipper);
  bool flipperHasLine = hasAnyLine(board, flipper);
  bool otherHasLine = hasAnyLine(board, other);

  int winner = 0;
  int result = 0;   // 0 nobody, 1 only flipper, 2 only other, 3 both
  if (flipperHasLine && otherHasLine) { result = 3; winner = other; }
  else if (flipperHasLine)            { result = 1; winner = flipper; }
  else if (otherHasLine)              { result = 2; winner = other; }
  send("FLIP_RESULT", result);

  if (winner != 0) {
    score[winner] += 5;
    phase = GAME_OVER;
    send("FLIP_WIN", winner);
    sendScores();
  } else {
    // Nobody has a line: play on, other player's turn, no more flips.
    turn = other;
    phase = PLAYING;
    send("TURN", turn);
  }
}

// The physical part of a flip, used by both modes: warn, turn, settle.
void doFlipMotion() {
  delay(FLIP_WARNING_MS);              // time to take hands away

  int newSide = 1 - boardSide;
  moveServoSlowly(angleForSide(boardSide), angleForSide(newSide));
  boardSide = newSide;
  memory.putInt("side", boardSide);    // survives a restart

  delay(SETTLE_MS);                    // coins slide to the new bottom

  // Magnets moving past the sensors during the turn are not new coins.
  for (int c = 0; c < COLS; c++) {
    coinSeen[c] = false;
    lastCoinTime[c] = millis();
  }
}

// Prototype mode: the app runs the game, the ESP32 is its hands.
void handleMessagePrototypeMode(const char* name, int value) {
  if (strcmp(name, "FLIP") == 0) {
    if (value == 1) {                  // FLIP||0 (skip) needs nothing
      send("FLIP_START", 1);
      doFlipMotion();
      send("FLIP_DONE", 1);            // board has turned, coins settled
    }
  }
  else if (strcmp(name, "SIMDROP") == 0) {     // testing without sensors
    if (value < 0 || value >= COLS) { send("ERROR", "bad_column"); return; }
    handleCoin(value);
  }
  else if (strcmp(name, "SYNC") == 0) {
    send("READY", 1);
  }
  // Anything else (COL sent by the app itself, NEWGAME, ...) is ignored.
}

// Turn the servo one degree at a time so the board moves gently.
void moveServoSlowly(int fromAngle, int toAngle) {
  int step = (toAngle > fromAngle) ? 1 : -1;
  for (int angle = fromAngle; angle != toAngle; angle += step) {
    flipServo.write(angle);
    delay(SERVO_STEP_MS);
  }
  flipServo.write(toAngle);
}

int angleForSide(int side) {
  return (side == 0) ? SIDE_A_ANGLE : SIDE_B_ANGLE;
}

// ---------------------------------------------------------------------
//  Start a fresh game (players have emptied the board by hand)
// ---------------------------------------------------------------------
void startNewGame() {
  clearBoard(board);
  turn = RED;                          // red always starts
  flipUsed = false;
  flipper = 0;
  phase = PLAYING;
  for (int c = 0; c < COLS; c++) {     // forget coins seen while emptying
    coinSeen[c] = false;
    lastCoinTime[c] = millis();
  }
  sendBoard("STATE");
  send("PATTERN_OK", pattern);
  send("TURN", turn);
}

// ---------------------------------------------------------------------
//  Messages FROM the app (through ProtoPie Connect)
// ---------------------------------------------------------------------
void handleMessage(const char* name, const char* valueText) {
  int value = atoi(valueText);         // "3" -> 3 (no value -> 0)

  if (appRunsTheGame) {
    handleMessagePrototypeMode(name, value);
    return;
  }

  if (strcmp(name, "PATTERN") == 0) {          // players chose a pattern
    if (value < 0 || value >= PATTERN_COUNT) { send("ERROR", "bad_pattern"); return; }
    if (phase == PLAYING || phase == CHOOSING_FLIP || phase == FLIPPING) {
      send("ERROR", "game_running");   // the pattern can't change mid-game
      return;
    }
    pattern = value;
    send("PATTERN_OK", pattern);
  }
  else if (strcmp(name, "NEWGAME") == 0) {     // Start game pressed
    startNewGame();
  }
  else if (strcmp(name, "FLIP") == 0) {        // Flip (1) or Skip (0)
    if (phase != CHOOSING_FLIP) { send("ERROR", "no_flip_now"); return; }
    if (value == 1) {
      doFlip();
    } else {
      // Skip: nothing moves, other player's turn, the flip stays available
      phase = PLAYING;
      turn = otherPlayer(turn);
      send("TURN", turn);
    }
  }
  else if (strcmp(name, "RESET_SCORE") == 0) { // new pair of players
    score[RED] = 0;
    score[YELLOW] = 0;
    sendScores();
  }
  else if (strcmp(name, "SIMDROP") == 0) {     // testing without sensors
    if (value < 0 || value >= COLS) { send("ERROR", "bad_column"); return; }
    handleCoin(value);
  }
  else if (strcmp(name, "SYNC") == 0) {        // app (re)opened: send all
    sendEverything();
  }
  else {
    send("ERROR", "unknown_message");
  }
}

// Read letters from USB. A message ends with an end-of-line, an "end of
// text" mark (ProtoPie Connect 1.9+ sends one), or a 50 ms pause.
void readMessages() {
  while (Serial.available() > 0) {
    char letter = (char)Serial.read();
    lastLetterTime = millis();
    if (letter == '\n' || letter == '\r' || letter == '\0') {
      finishMessage();
    } else if (incomingLength < (int)sizeof(incoming) - 1) {
      incoming[incomingLength++] = letter;
    }
  }
  if (incomingLength > 0 && millis() - lastLetterTime > 50) {
    finishMessage();
  }
}

// Split "NAME||VALUE" into its two halves and act on it.
void finishMessage() {
  if (incomingLength == 0) return;
  incoming[incomingLength] = '\0';
  incomingLength = 0;

  char* name = incoming;
  while (*name == ' ') name++;               // ignore stray spaces
  const char* value = "";
  char* bars = strstr(name, "||");
  if (bars != nullptr) {
    *bars = '\0';                            // end the name at the bars
    value = bars + 2;                        // the value starts after them
  }
  if (*name == '\0') return;
  handleMessage(name, value);
}

// ---------------------------------------------------------------------
//  Messages TO the app. Each one is a line:  NAME||VALUE
// ---------------------------------------------------------------------
void send(const char* name, const char* value) {
  Serial.print(name);
  Serial.print("||");
  Serial.println(value);
}

void send(const char* name, int value) {
  Serial.print(name);
  Serial.print("||");
  Serial.println(value);
}

void sendBoard(const char* name) {
  char text[43];
  boardToText(board, text);
  send(name, text);
}

void sendScores() {
  send("SCORE1", score[RED]);
  send("SCORE2", score[YELLOW]);
}

// Everything the app needs to draw the current situation from scratch.
void sendEverything() {
  sendBoard("STATE");
  send("PATTERN_OK", pattern);
  sendScores();
  if (phase == PLAYING)       send("TURN", turn);
  if (phase == CHOOSING_FLIP) send("FLIP_READY", flipper);
  if (phase == WAITING_FOR_START || phase == GAME_OVER) send("PHASE", "start");
}
