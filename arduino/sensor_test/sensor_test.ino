// =====================================================================
//  sensor_test  ·  Step 3 of the walkthrough: are the coin sensors OK?
// =====================================================================
//  Upload, open Tools > Serial Monitor at 9600 baud, then pass a coin
//  (or a magnet, south face towards the sensor) past each column.
//  Every time a column's wire goes LOW you get a line like:
//      column 3 (D19): coin 5
//  Goal before moving on: 50 drops per column, every drop counted ONCE.
//  Also printed every 2 s: the live state of all 7 wires (1 = no magnet,
//  0 = magnet there). All should read 1 with no coin in front.
// =====================================================================

const int COLUMN_PINS[7] = {23, 22, 21, 19, 18, 5, 15};
const char* PIN_NAMES[7] = {"D23", "D22", "D21", "D19", "D18", "D5", "D15"};
const unsigned long COIN_LOCKOUT_MS = 400;   // same as the game

volatile bool coinSeen[7];
unsigned long lastCoinTime[7];
int coinCount[7];
unsigned long lastReport = 0;

void IRAM_ATTR onCoin(void* columnNumber) {
  coinSeen[(int)(intptr_t)columnNumber] = true;
}

void setup() {
  Serial.begin(9600);
  for (int c = 0; c < 7; c++) {
    pinMode(COLUMN_PINS[c], INPUT_PULLUP);
    attachInterruptArg(digitalPinToInterrupt(COLUMN_PINS[c]), onCoin,
                       (void*)(intptr_t)c, FALLING);
  }
  Serial.println("Sensor test ready. Drop coins!");
}

void loop() {
  for (int c = 0; c < 7; c++) {
    if (coinSeen[c]) {
      coinSeen[c] = false;
      unsigned long now = millis();
      if (now - lastCoinTime[c] > COIN_LOCKOUT_MS) {
        lastCoinTime[c] = now;
        coinCount[c]++;
        Serial.print("column ");
        Serial.print(c);
        Serial.print(" (");
        Serial.print(PIN_NAMES[c]);
        Serial.print("): coin ");
        Serial.println(coinCount[c]);
      } else {
        Serial.print("   (column ");
        Serial.print(c);
        Serial.println(" rang twice for one coin: ignored, that's fine)");
      }
    }
  }

  if (millis() - lastReport > 2000) {
    lastReport = millis();
    Serial.print("wires now: ");
    for (int c = 0; c < 7; c++) {
      Serial.print(digitalRead(COLUMN_PINS[c]));
      Serial.print(' ');
    }
    Serial.println();
  }
}
