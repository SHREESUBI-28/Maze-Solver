#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_VL6180X.h>

// === Motor pins (Raspberry Pi Pico, example) ===
#define LEFT_M1  14
#define LEFT_M2  15
#define RIGHT_M1 12
#define RIGHT_M2 13

// === I2C pins for Raspberry Pi Pico ===
// SDA = GP0, SCL = GP1 by default

// === Sensor shutdown pins ===
#define FRONT_XSHUT 19
#define RIGHT_XSHUT 20
#define LEFT_XSHUT  18

// === Create sensor objects ===
Adafruit_VL6180X sensorFront = Adafruit_VL6180X();
Adafruit_VL6180X sensorRight = Adafruit_VL6180X();
Adafruit_VL6180X sensorLeft  = Adafruit_VL6180X();

// === Control constants ===
#define BASE_SPEED     180    // Your preferred forward speed
#define WALL_DISTANCE  150    // Target = 15 cm (hug left wall)
#define FRONT_STOP     120    // Obstacle ahead → adjust if <12 cm
#define GAP_DISTANCE   200    // Treat anything beyond this as "no wall"

// === Helper: enable/disable sensor ===
void sensorEnable(int pin, bool state) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, state ? HIGH : LOW);
}

// === Setup ===
void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Motor pins
  pinMode(LEFT_M1, OUTPUT);
  pinMode(LEFT_M2, OUTPUT);
  pinMode(RIGHT_M1, OUTPUT);
  pinMode(RIGHT_M2, OUTPUT);

  // Reset all sensors
  sensorEnable(FRONT_XSHUT, false);
  sensorEnable(RIGHT_XSHUT, false);
  sensorEnable(LEFT_XSHUT,  false);
  delay(10);

  // Enable sensors with unique I2C addresses
  sensorEnable(FRONT_XSHUT, true);
  delay(10);
  if (!sensorFront.begin()) { Serial.println("Front sensor fail"); while(1); }
  sensorFront.setAddress(0x30);

  sensorEnable(RIGHT_XSHUT, true);
  delay(10);
  if (!sensorRight.begin()) { Serial.println("Right sensor fail"); while(1); }
  sensorRight.setAddress(0x31);

  sensorEnable(LEFT_XSHUT, true);
  delay(10);
  if (!sensorLeft.begin()) { Serial.println("Left sensor fail"); while(1); }
  sensorLeft.setAddress(0x32);

  Serial.println("Sensors ready - Left wall hug mode");
}

// === Main loop ===
void loop() {
  int distFront = sensorFront.readRange();
  int distLeft  = sensorLeft.readRange();

  // Filter invalid reads
  if (distFront == 255) distFront = GAP_DISTANCE;
  if (distLeft  == 255) distLeft  = GAP_DISTANCE;

  Serial.print("F: "); Serial.print(distFront);
  Serial.print("  L: "); Serial.println(distLeft);

  // --- Behavior ---
  if (distFront < FRONT_STOP) {
    // Obstacle too close ahead → turn right to avoid crash
    turnRight(BASE_SPEED);
  } 
  else {
    // Hug left wall
    if (distLeft > WALL_DISTANCE + 20) {
      // Too far from left wall → move left
      softLeft(BASE_SPEED);
    } 
    else if (distLeft < WALL_DISTANCE - 20) {
      // Too close to wall → move right
      softRight(BASE_SPEED);
    } 
    else {
      // Perfect distance → move straight
      moveForward(BASE_SPEED, BASE_SPEED);
    }
  }

  delay(50); // refresh rate
}

// === Motor functions ===
void moveForward(int leftSpd, int rightSpd) {
  analogWrite(LEFT_M1, leftSpd);
  analogWrite(LEFT_M2, 0);
  analogWrite(RIGHT_M1, 0);
  analogWrite(RIGHT_M2, rightSpd);
}

void turnLeft(int speed) {
  analogWrite(LEFT_M1, 0);
  analogWrite(LEFT_M2, speed);
  analogWrite(RIGHT_M1, 0);
  analogWrite(RIGHT_M2, speed);
}

void turnRight(int speed) {
  analogWrite(LEFT_M1, speed);
  analogWrite(LEFT_M2, 0);
  analogWrite(RIGHT_M1, speed);
  analogWrite(RIGHT_M2, 0);
}

void softLeft(int speed) {
  analogWrite(LEFT_M1, speed * 0.7); // slow left motor
  analogWrite(LEFT_M2, 0);
  analogWrite(RIGHT_M1, 0);
  analogWrite(RIGHT_M2, speed);
}

void softRight(int speed) {
  analogWrite(LEFT_M1, speed);
  analogWrite(LEFT_M2, 0);
  analogWrite(RIGHT_M1, 0);
  analogWrite(RIGHT_M2, speed * 0.7); // slow right motor
}

void stopMotors() {
  analogWrite(LEFT_M1, 0);
  analogWrite(LEFT_M2, 0);
  analogWrite(RIGHT_M1, 0);
  analogWrite(RIGHT_M2, 0);
}

//folk race