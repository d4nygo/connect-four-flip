// =====================================================================
//  servo_test  ·  Step 4 of the walkthrough: find the two flip angles
// =====================================================================
//  Needs the ESP32Servo library. Servo signal on D4, servo power from
//  the battery rail (NOT the ESP32), grounds joined.
//
//  FIRST TIME: test the servo with nothing attached (horn only).
//  Then with the board, a few degrees at a time.
//
//  Open the Serial Monitor at 9600 baud, "Newline", and type a number
//  from 0 to 180, then Enter. The servo moves slowly to that angle.
//  Find the angle where the board is perfectly level one way up
//  (SIDE_A_ANGLE) and the other way up (SIDE_B_ANGLE), and write them
//  in connect_four_flip/config.h.
//  If 0 and 180 are less than half a turn apart, the servo needs wider
//  pulses: change MIN_US / MAX_US here (and in config.h) a little.
// =====================================================================
#include <ESP32Servo.h>

const int SERVO_PIN = 4;     // D4
const int MIN_US = 500;
const int MAX_US = 2500;
const int START_ANGLE = 90;  // middle, so the first move is small

Servo flipServo;
int current = START_ANGLE;

void setup() {
  Serial.begin(9600);
  flipServo.setPeriodHertz(50);
  flipServo.attach(SERVO_PIN, MIN_US, MAX_US);
  flipServo.write(current);
  Serial.println("Servo test. Type an angle 0-180 and press Enter.");
}

void loop() {
  if (Serial.available() > 0) {
    int target = Serial.parseInt();          // reads the number you typed
    while (Serial.available() > 0) Serial.read();   // drop the Enter
    if (target < 0 || target > 180) {
      Serial.println("Please type 0 to 180.");
      return;
    }
    Serial.print("Moving from ");
    Serial.print(current);
    Serial.print(" to ");
    Serial.println(target);
    int step = (target > current) ? 1 : -1;
    while (current != target) {               // 1 degree every 20 ms
      current += step;
      flipServo.write(current);
      delay(20);
    }
    Serial.print("Now at ");
    Serial.println(current);
  }
}
