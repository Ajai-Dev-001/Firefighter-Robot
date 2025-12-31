#include <Servo.h>

// Motor driver pins
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 10

// Pump relay pin
#define pump 6

// Servo pin
#define servoPin 5
Servo nozzle;

// Flame sensors
#define leftSensor A0
#define frontSensor A1
#define rightSensor A2

// Thresholds (will adjust automatically in setup)
int fireThreshold;
int closeThreshold;

void setup() {
  // Motor setup
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Pump relay setup
  pinMode(pump, OUTPUT);
  digitalWrite(pump, HIGH);  // Pump OFF (active LOW relay)

  // Servo setup
  nozzle.attach(servoPin);
  nozzle.write(90);

  Serial.begin(9600);
  delay(2000);

  // ---------- SENSOR CALIBRATION ----------
  long leftSum = 0, frontSum = 0, rightSum = 0;
  for (int i = 0; i < 20; i++) {
    leftSum += analogRead(leftSensor);
    frontSum += analogRead(frontSensor);
    rightSum += analogRead(rightSensor);
    delay(50);
  }
  int baseLeft = leftSum / 20;
  int baseFront = frontSum / 20;
  int baseRight = rightSum / 20;

  int baseAvg = (baseLeft + baseFront + baseRight) / 3;

  // Fire must drop well below this value to be considered detected
  fireThreshold = baseAvg - 150;   // adjust margin if needed
  closeThreshold = baseAvg - 400;  // very close fire

  if (closeThreshold < 50) closeThreshold = 50; // safety

  Serial.print("Calibration done. fireThreshold = ");
  Serial.print(fireThreshold);
  Serial.print("  closeThreshold = ");
  Serial.println(closeThreshold);
}

void loop() {
  int leftVal = readAverage(leftSensor);
  int frontVal = readAverage(frontSensor);
  int rightVal = readAverage(rightSensor);

  Serial.print("L: "); Serial.print(leftVal);
  Serial.print(" F: "); Serial.print(frontVal);
  Serial.print(" R: "); Serial.println(rightVal);

  // Check if fire detected
  if (leftVal < fireThreshold || frontVal < fireThreshold || rightVal < fireThreshold) {
    
    // Fire is close -> stop and extinguish
    if (frontVal < closeThreshold) {
      stopMotors();
      extinguishFire();
    } 
    // Move towards fire
    else {
      if ((leftVal + 30) < rightVal) {
        turnLeft();
      } 
      else if ((rightVal + 30) < leftVal) {
        turnRight();
      } 
      else {
        moveForward();
      }
    }
  } 
  else {
    stopMotors();   // No fire -> stay still
  }

  delay(200);  // smoother readings
}

// ---------- Sensor Averaging ----------
int readAverage(int pin) {
  long sum = 0;
  for (int i = 0; i < 5; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return sum / 5;
}

// ---------- Motor Functions ----------
void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ---------- Pump + Servo ----------
void extinguishFire() {
  digitalWrite(pump, LOW); // Pump ON

  // Keep spraying until fire is gone
  while (analogRead(frontSensor) < fireThreshold) {
    for (int angle = 70; angle <= 110; angle += 5) {
      nozzle.write(angle);
      delay(120);
    }
    for (int angle = 110; angle >= 70; angle -= 5) {
      nozzle.write(angle);
      delay(120);
    }
  }

  digitalWrite(pump, HIGH); // Pump OFF
}




