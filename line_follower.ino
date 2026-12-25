/*
  Line Follower Robot (two-sensor version)


  Hardware
    - Arduino UNO
    - L298N dual H-bridge motor driver (remove the ENA and ENB jumper caps so PWM works)
    - 2x IR line sensor modules with a digital output (DO pin), mounted at the front,
      one on each side of the line
    - 2x 5 V DC motors (left and right wheel)
    - 2x 3.7 V Li-ion cells in series (7.4 V nominal) into the L298N 12 V terminal

  How it steers
    The line runs BETWEEN the two sensors. Normally both sensors see the floor and the
    robot drives straight. When the line moves under one sensor, the robot turns toward
    that side. If that sensor stays on the line for PIVOT_AFTER_MS (a sharp corner), the
    inner wheel reverses so the robot pivots instead of just curving.

  Sensor polarity
    Modules differ: some output HIGH over a dark line, some LOW. With LINE_AUTO the
    sketch works it out at power-up. Switch the robot on with the line between the
    sensors (both sensors over the floor). Whatever level they read then is treated as
    "floor", and the opposite level as "line". Set LINE_IS_HIGH or LINE_IS_LOW below to
    skip this.
*/

// ---------------- PIN MAP ----------------

const uint8_t PIN_SENSOR_LEFT  = 2;    // left IR module, DO
const uint8_t PIN_SENSOR_RIGHT = 3;    // right IR module, DO

// Left motor (L298N channel A)
const uint8_t PIN_ENA = 5;             // PWM speed
const uint8_t PIN_IN1 = 7;
const uint8_t PIN_IN2 = 8;

// Right motor (L298N channel B)
const uint8_t PIN_ENB = 6;             // PWM speed
const uint8_t PIN_IN3 = 9;
const uint8_t PIN_IN4 = 10;

const uint8_t PIN_STATUS_LED = LED_BUILTIN;   // D13

// ---------------- SETTINGS ----------------

enum LinePolarity { LINE_AUTO, LINE_IS_HIGH, LINE_IS_LOW };
const LinePolarity LINE_POLARITY = LINE_AUTO;

// Speeds are PWM values, 0-255. Negative means reverse.
const int BASE_SPEED  = 140;   // both wheels, driving straight
const int TURN_OUTER  = 170;   // outer wheel while curving
const int TURN_INNER  = 40;    // inner wheel while curving
const int PIVOT_OUTER = 170;   // outer wheel while pivoting (sharp corner)
const int PIVOT_INNER = -110;  // inner wheel while pivoting (reverses)

// A side sensor held on the line this long counts as a sharp corner.
const unsigned long PIVOT_AFTER_MS = 150;

// Hard cap on PWM. The motors are rated 5 V but the battery is 7.4 V (8.4 V fully
// charged); the L298N drops roughly 2 V, so the motors still see more than 5 V at
// full duty. Lower this if the motors run hot.
const int MAX_PWM = 220;

// Set to true if a wheel spins the wrong way (or swap that motor's two wires).
const bool LEFT_MOTOR_INVERT  = false;
const bool RIGHT_MOTOR_INVERT = false;

// Time to place the robot on the track after power-up.
const unsigned long START_DELAY_MS = 3000;

// Print sensor states over Serial (115200 baud) about 5 times a second.
const bool DEBUG_SERIAL = false;

// ---------------- STATE ----------------

bool lineIsHigh = false;               // decided in setup()

bool prevLeftOn  = false;
bool prevRightOn = false;
unsigned long leftOnSince  = 0;
unsigned long rightOnSince = 0;
unsigned long lastDebug = 0;

// ---------------- HELPERS ----------------

bool onLine(uint8_t pin) {
  bool level = digitalRead(pin) == HIGH;
  return lineIsHigh ? level : !level;
}

void setMotor(uint8_t en, uint8_t inA, uint8_t inB, int speed, bool invert) {
  if (invert) speed = -speed;
  speed = constrain(speed, -MAX_PWM, MAX_PWM);

  if (speed > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
    analogWrite(en, speed);
  } else if (speed < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
    analogWrite(en, -speed);
  } else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    analogWrite(en, 0);
  }
}

void drive(int leftSpeed, int rightSpeed) {
  setMotor(PIN_ENA, PIN_IN1, PIN_IN2, leftSpeed,  LEFT_MOTOR_INVERT);
  setMotor(PIN_ENB, PIN_IN3, PIN_IN4, rightSpeed, RIGHT_MOTOR_INVERT);
}

void blinkLed(unsigned long totalMs, unsigned long periodMs) {
  unsigned long start = millis();
  while (millis() - start < totalMs) {
    digitalWrite(PIN_STATUS_LED, HIGH);
    delay(periodMs / 2);
    digitalWrite(PIN_STATUS_LED, LOW);
    delay(periodMs / 2);
  }
}

// Decides which logic level means "line".
void detectPolarity() {
  if (LINE_POLARITY == LINE_IS_HIGH) { lineIsHigh = true;  return; }
  if (LINE_POLARITY == LINE_IS_LOW)  { lineIsHigh = false; return; }

  // AUTO: both sensors must agree for 300 ms. Both are over the floor, so that
  // shared level is the floor level and the opposite level is the line.
  int agreeCount = 0;
  unsigned long lastMessage = 0;
  while (agreeCount < 30) {
    int l = digitalRead(PIN_SENSOR_LEFT);
    int r = digitalRead(PIN_SENSOR_RIGHT);
    if (l == r) {
      agreeCount++;
      lineIsHigh = (l == LOW);        // floor reads LOW -> line reads HIGH
    } else {
      agreeCount = 0;
      digitalWrite(PIN_STATUS_LED, !digitalRead(PIN_STATUS_LED));
      if (millis() - lastMessage > 1000) {
        lastMessage = millis();
        Serial.println(F("Sensors disagree: put the robot with the line between the sensors."));
      }
    }
    delay(10);
  }
  digitalWrite(PIN_STATUS_LED, LOW);
}

// ---------------- SETUP / LOOP ----------------

void setup() {
  Serial.begin(115200);

  pinMode(PIN_SENSOR_LEFT, INPUT);
  pinMode(PIN_SENSOR_RIGHT, INPUT);

  pinMode(PIN_ENA, OUTPUT);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_ENB, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);
  pinMode(PIN_STATUS_LED, OUTPUT);

  drive(0, 0);

  blinkLed(START_DELAY_MS, 400);      // place the robot on the track now
  detectPolarity();

  Serial.print(F("Line reads "));
  Serial.println(lineIsHigh ? F("HIGH") : F("LOW"));
  digitalWrite(PIN_STATUS_LED, HIGH); // running
}

void loop() {
  unsigned long now = millis();
  bool leftOn  = onLine(PIN_SENSOR_LEFT);
  bool rightOn = onLine(PIN_SENSOR_RIGHT);

  if (leftOn  && !prevLeftOn)  leftOnSince  = now;
  if (rightOn && !prevRightOn) rightOnSince = now;
  prevLeftOn  = leftOn;
  prevRightOn = rightOn;

  if (leftOn && rightOn) {
    // Both on the line (a wide mark or a corner tip): keep going straight.
    drive(BASE_SPEED, BASE_SPEED);
  } else if (leftOn) {
    // Line is under the left sensor: turn left (left wheel is the inner wheel).
    bool sharp = (now - leftOnSince) >= PIVOT_AFTER_MS;
    drive(sharp ? PIVOT_INNER : TURN_INNER, sharp ? PIVOT_OUTER : TURN_OUTER);
  } else if (rightOn) {
    bool sharp = (now - rightOnSince) >= PIVOT_AFTER_MS;
    drive(sharp ? PIVOT_OUTER : TURN_OUTER, sharp ? PIVOT_INNER : TURN_INNER);
  } else {
    drive(BASE_SPEED, BASE_SPEED);
  }

  if (DEBUG_SERIAL && now - lastDebug >= 200) {
    lastDebug = now;
    Serial.print(F("L:"));
    Serial.print(leftOn ? 1 : 0);
    Serial.print(F(" R:"));
    Serial.println(rightOn ? 1 : 0);
  }
}
