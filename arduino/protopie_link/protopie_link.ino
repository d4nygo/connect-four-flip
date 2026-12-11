// =====================================================================
//  protopie_link.ino  ·  Connect Four Flip board <-> ProtoPie (one file)
// =====================================================================
//  Prototype mode: the ProtoPie app runs the rules and the score.
//  This sketch is the board's "hands and eyes":
//    coin falls in column c   ->  sends   COL||c        (c = 0..6, 0 = left)
//    app sends FLIP||1        ->  sends   FLIP_START||1, turns the board,
//                                 then    FLIP_DONE||1
//    app sends FLIP||0 (skip) ->  nothing happens
//    app sends SIMDROP||c     ->  pretends a coin fell in column c (testing)
//  On start it sends READY||1.
//  Needs the ESP32Servo library. Baud 9600 (same in ProtoPie Connect).
// =====================================================================
#include <ESP32Servo.h>
#include <Preferences.h>

// ---- Pins (wiring v3) ------------------------------------------------
//        Column:              0   1   2   3   4   5   6
const int COLUMN_PINS[7] = {23, 22, 21, 19, 18,  5, 15};
const int SERVO_PIN = 4;

// ---- Servo -----------------------------------------------------------
const int SERVO_MIN_US = 500;      // pulse range for a full 180 degrees
const int SERVO_MAX_US = 2500;
const int SIDE_A_ANGLE = 0;        // tune with servo_test
const int SIDE_B_ANGLE = 180;
const int SERVO_STEP_MS = 20;      // 20 ms per degree = 3.6 s per flip

// ---- Timing ----------------------------------------------------------
const unsigned long COIN_LOCKOUT_MS = 400;  // one coin = one message
const unsigned long BURST_WINDOW_MS = 150;  // wait this long after a coin
                                            // to see if other columns fire
const int BURST_COLUMNS = 3;                // 3+ columns at once = noise
                                            // (power dip, bump), not coins
const unsigned long COIN_GAP_MS = 800;      // min time between two coins
const unsigned long FLIP_WARNING_MS = 2000; // hands off before turning
const unsigned long SETTLE_MS       = 1500; // coins slide down after turn
const long BAUD_RATE = 9600;

Servo flipServo;
Preferences memory;
int boardSide = 0;                         // 0 = side A up, 1 = side B up

volatile bool coinSeen[7] = {false};       // set by the sensor interrupt
unsigned long lastCoinTime[7] = {0};
bool hitInWindow[7] = {false};             // columns that fired in window
int firstColumn = -1;                      // first column of the window
unsigned long windowStart = 0;
unsigned long lastSentTime = 0;

char incoming[40];                         // message being received
int incomingLength = 0;
unsigned long lastLetterTime = 0;

// ---------------------------------------------------------------------
void IRAM_ATTR onCoin(void* columnNumber) {
  coinSeen[(int)(intptr_t)columnNumber] = true;
}

void send(const char* name, int value) {
  Serial.print(name);
  Serial.print("||");
  Serial.println(value);
}

int angleForSide(int side) {
  return side == 0 ? SIDE_A_ANGLE : SIDE_B_ANGLE;
}

void moveServoSlowly(int fromAngle, int toAngle) {
  int step = (toAngle > fromAngle) ? 1 : -1;
  for (int a = fromAngle; a != toAngle; a += step) {
    flipServo.write(a);
    delay(SERVO_STEP_MS);
  }
  flipServo.write(toAngle);
}

void flipBoard() {
  send("FLIP_START", 1);
  delay(FLIP_WARNING_MS);
  int newSide = 1 - boardSide;
  moveServoSlowly(angleForSide(boardSide), angleForSide(newSide));
  boardSide = newSide;
  memory.putInt("side", boardSide);        // remembered after a restart
  delay(SETTLE_MS);
  for (int c = 0; c < 7; c++) {            // magnets passing during the
    coinSeen[c] = false;                   // turn are not new coins
    hitInWindow[c] = false;
    lastCoinTime[c] = millis();
  }
  firstColumn = -1;
  send("FLIP_DONE", 1);
}

// "NAME||VALUE" from ProtoPie
void handleMessage(const char* name, int value) {
  if (strcmp(name, "FLIP") == 0 && value == 1) {
    flipBoard();
  } else if (strcmp(name, "SIMDROP") == 0 && value >= 0 && value <= 6) {
    send("COL", value);
  } else if (strcmp(name, "SYNC") == 0) {
    send("READY", 1);
  }
}

void finishMessage() {
  if (incomingLength == 0) return;
  incoming[incomingLength] = '\0';
  incomingLength = 0;
  char* name = incoming;
  while (*name == ' ') name++;
  int value = 0;
  char* bars = strstr(name, "||");
  if (bars != nullptr) {
    *bars = '\0';
    value = atoi(bars + 2);
  }
  if (*name != '\0') handleMessage(name, value);
}

// A message ends with a new line, a '\0' (ProtoPie Connect sends one)
// or a 50 ms pause.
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
  if (incomingLength > 0 && millis() - lastLetterTime > 50) finishMessage();
}

// ---------------------------------------------------------------------
void setup() {
  Serial.begin(BAUD_RATE);

  for (int c = 0; c < 7; c++) {
    pinMode(COLUMN_PINS[c], INPUT_PULLUP);
    attachInterruptArg(digitalPinToInterrupt(COLUMN_PINS[c]), onCoin,
                       (void*)(intptr_t)c, FALLING);
  }

  memory.begin("flipboard", false);
  boardSide = memory.getInt("side", 0);

  flipServo.setPeriodHertz(50);
  flipServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  flipServo.write(angleForSide(boardSide));  // hold where it is

  send("READY", 1);
}

void loop() {
  readMessages();

  // 1. Note every column that fired (ignoring repeats from one coin).
  for (int c = 0; c < 7; c++) {
    if (coinSeen[c]) {
      coinSeen[c] = false;
      if (millis() - lastCoinTime[c] > COIN_LOCKOUT_MS) {
        hitInWindow[c] = true;
        if (firstColumn < 0) { firstColumn = c; windowStart = millis(); }
      }
    }
  }

  // 2. 150 ms after the first one, decide: real coin or noise?
  if (firstColumn >= 0 && millis() - windowStart >= BURST_WINDOW_MS) {
    int count = 0;
    for (int c = 0; c < 7; c++) {
      if (hitInWindow[c]) { count++; lastCoinTime[c] = millis(); }
      hitInWindow[c] = false;
    }
    // A coin is in ONE column. Many at once = electrical glitch: ignore.
    if (count < BURST_COLUMNS && millis() - lastSentTime > COIN_GAP_MS) {
      send("COL", firstColumn);
      lastSentTime = millis();
    }
    firstColumn = -1;
  }
}
