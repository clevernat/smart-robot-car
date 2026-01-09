/*══════════════════════════════════════════════════════════════════════════════
  ELEGOO Smart Robot Car Kit V4.0 - FINAL CODE WITH DOCUMENTATION
  Version: 1.0 FINAL
  Date: 2026-01-04
  
  Features:
  - Manual control via IR remote
  - Line tracking mode
  - Obstacle avoidance with 3-way scanning
  - Auto-follow mode with servo tracking
  - Non-blocking realtime operation
  - RGB status LED feedback
  
  Hardware: ELEGOO Smart Robot Car Kit V4.0
  Board: Arduino Uno
  Motor Driver: TB6612FNG
══════════════════════════════════════════════════════════════════════════════*/

//══════════════════════════════════════════════════════════════════════════════
// LIBRARIES - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
#include <Servo.h>
#include <IRremote.hpp>
#include <Adafruit_NeoPixel.h>

//══════════════════════════════════════════════════════════════════════════════
// PIN DEFINITIONS - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
// Motor driver pins
#define STBY 3
#define PWM_R 5
#define PWM_L 6
#define DIR_R 7
#define DIR_L 8

// Ultrasonic sensor pins
#define TRIG_PIN 13
#define ECHO_PIN 12

// Servo pin
#define SERVO_PIN 10

// Line sensor pins
#define LINE_L A2
#define LINE_M A1
#define LINE_R A0

// IR receiver pin
#define IR_PIN 9

// RGB LED pin
#define RGB_PIN 4
#define RGB_COUNT 1

//══════════════════════════════════════════════════════════════════════════════
// HARDWARE OBJECTS - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
Servo head;
Adafruit_NeoPixel rgb(RGB_COUNT, RGB_PIN, NEO_GRB + NEO_KHZ800);

//══════════════════════════════════════════════════════════════════════════════
// IR REMOTE COMMANDS - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
#define CMD_FORWARD 70
#define CMD_BACKWARD 21
#define CMD_LEFT 68
#define CMD_RIGHT 67
#define CMD_STOP 64
#define CMD_MODE_LINE 22
#define CMD_MODE_OBSTACLE 25
#define CMD_MODE_FOLLOW 13
#define CMD_THRESH_UP 12
#define CMD_THRESH_RESET 24
#define CMD_THRESH_DOWN 94
#define CMD_SPEED_UP 8
#define CMD_SPEED_RESET 28
#define CMD_SPEED_DOWN 90
#define CMD_RESET 82

//══════════════════════════════════════════════════════════════════════════════
// ROBOT MODES - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
enum RobotMode { MANUAL, LINE, OBSTACLE, FOLLOW };
RobotMode mode = MANUAL;

//══════════════════════════════════════════════════════════════════════════════
// GLOBAL SETTINGS - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
int speedVal = 160;
int lineThreshold = 500;

//══════════════════════════════════════════════════════════════════════════════
// SERVO CONSTANTS - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
const int SERVO_CENTER = 90;
const int SERVO_RIGHT = 20;
const int SERVO_LEFT = 160;

//══════════════════════════════════════════════════════════════════════════════
// NON-BLOCKING SERVO CONTROL - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
int servoPos = SERVO_CENTER;
int servoTarget = SERVO_CENTER;
unsigned long servoTimer = 0;

void updateServo() {
  if (millis() - servoTimer >= 15) {
    servoTimer = millis();
    if (servoPos < servoTarget) {
      servoPos += 3;
      if (servoPos > servoTarget) servoPos = servoTarget;
      head.write(servoPos);
    } else if (servoPos > servoTarget) {
      servoPos -= 3;
      if (servoPos < servoTarget) servoPos = servoTarget;
      head.write(servoPos);
    }
  }
}

void setServoTarget(int angle) {
  servoTarget = constrain(angle, SERVO_RIGHT, SERVO_LEFT);
}

bool servoReached() {
  return servoPos == servoTarget;
}

//══════════════════════════════════════════════════════════════════════════════
// OBSTACLE AVOIDANCE STATE MACHINE - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
enum ObsState { OBS_MOVING, OBS_SCANNING, OBS_BACKING, OBS_TURNING };
ObsState obsState = OBS_MOVING;
int obsScanStep = 0;
unsigned long obsTimer = 0;
int scanLeft = 0, scanCenter = 0, scanRight = 0;

//══════════════════════════════════════════════════════════════════════════════
// AUTO-FOLLOW STATE - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
int followServoAngle = SERVO_CENTER;
int followScanDirection = 1;
unsigned long followScanTimer = 0;
unsigned long followMoveTimer = 0;

//══════════════════════════════════════════════════════════════════════════════
// RGB LED FUNCTIONS - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void setRGB(int r, int g, int b) {
  rgb.setPixelColor(0, rgb.Color(r, g, b));
  rgb.show();
}

void rgbForMode() {
  if (mode == LINE) setRGB(0, 255, 0);
  else if (mode == OBSTACLE) setRGB(255, 180, 0);
  else if (mode == FOLLOW) setRGB(0, 0, 255);
  else setRGB(0, 0, 0);
}

//══════════════════════════════════════════════════════════════════════════════
// MOTOR CONTROL FUNCTIONS - TEST CODE
//══════════════════════════════════════════════════════════════════════════════
void stopMove() {
  analogWrite(PWM_R, 0);
  analogWrite(PWM_L, 0);
}

void forward() {
  digitalWrite(DIR_R, HIGH);
  digitalWrite(DIR_L, HIGH);
  analogWrite(PWM_R, speedVal);
  analogWrite(PWM_L, speedVal);
}

void backward() {
  digitalWrite(DIR_R, LOW);
  digitalWrite(DIR_L, LOW);
  analogWrite(PWM_R, speedVal);
  analogWrite(PWM_L, speedVal);
}

void leftSpin() {
  digitalWrite(DIR_R, HIGH);
  digitalWrite(DIR_L, LOW);
  analogWrite(PWM_R, speedVal);
  analogWrite(PWM_L, speedVal);
}

void rightSpin() {
  digitalWrite(DIR_R, LOW);
  digitalWrite(DIR_L, HIGH);
  analogWrite(PWM_R, speedVal);
  analogWrite(PWM_L, speedVal);
}

void turnLeft() {
  digitalWrite(DIR_R, HIGH);
  digitalWrite(DIR_L, HIGH);
  analogWrite(PWM_R, speedVal);
  analogWrite(PWM_L, speedVal / 2);
}

void turnRight() {
  digitalWrite(DIR_R, HIGH);
  digitalWrite(DIR_L, HIGH);
  analogWrite(PWM_R, speedVal / 2);
  analogWrite(PWM_L, speedVal);
}

//══════════════════════════════════════════════════════════════════════════════
// ULTRASONIC SENSOR - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
int readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long d = pulseIn(ECHO_PIN, HIGH, 30000);
  if (d == 0) return 999;
  return d / 58;
}

//══════════════════════════════════════════════════════════════════════════════
// LINE TRACKING MODE - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void lineMode() {
  int L = analogRead(LINE_L);
  int M = analogRead(LINE_M);
  int R = analogRead(LINE_R);

  bool onL = (L < lineThreshold);
  bool onM = (M < lineThreshold);
  bool onR = (R < lineThreshold);

  if (onM && !onL && !onR) {
    forward();
  } else if (onM && onL) {
    turnLeft();
  } else if (onM && onR) {
    turnRight();
  } else if (onL) {
    leftSpin();
  } else if (onR) {
    rightSpin();
  } else if (onL && onM && onR) {
    forward();
  } else {
    stopMove();
  }
}

//══════════════════════════════════════════════════════════════════════════════
// OBSTACLE AVOIDANCE MODE - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void obstacleMode() {
  switch (obsState) {
    case OBS_MOVING: {
      int dist = readDistanceCM();
      if (dist < 20) {
        stopMove();
        obsState = OBS_SCANNING;
        obsScanStep = 0;
        setServoTarget(SERVO_RIGHT);
      } else {
        forward();
      }
      break;
    }

    case OBS_SCANNING: {
      if (!servoReached()) break;
      
      if (obsScanStep == 0) {
        scanRight = readDistanceCM();
        setServoTarget(SERVO_CENTER);
        obsScanStep = 1;
      } else if (obsScanStep == 1) {
        scanCenter = readDistanceCM();
        setServoTarget(SERVO_LEFT);
        obsScanStep = 2;
      } else if (obsScanStep == 2) {
        scanLeft = readDistanceCM();
        setServoTarget(SERVO_CENTER);
        
        if (scanLeft > 25 || scanRight > 25 || scanCenter > 25) {
          obsState = OBS_TURNING;
          obsTimer = millis();
        } else {
          obsState = OBS_BACKING;
          obsTimer = millis();
          backward();
        }
      }
      break;
    }

    case OBS_BACKING: {
      if (millis() - obsTimer >= 500) {
        stopMove();
        obsState = OBS_TURNING;
        obsTimer = millis();
      }
      break;
    }

    case OBS_TURNING: {
      if (scanLeft > scanRight && scanLeft > scanCenter) {
        setRGB(0, 255, 255);
        leftSpin();
      } else if (scanRight > scanLeft && scanRight > scanCenter) {
        setRGB(255, 0, 255);
        rightSpin();
      } else {
        setRGB(255, 0, 0);
        rightSpin();
      }
      
      if (millis() - obsTimer >= 400) {
        stopMove();
        rgbForMode();
        obsState = OBS_MOVING;
      }
      break;
    }
  }
}

//══════════════════════════════════════════════════════════════════════════════
// AUTO-FOLLOW MODE - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void followMode() {
  if (millis() - followScanTimer >= 100) {
    followScanTimer = millis();
    
    int dist = readDistanceCM();
    
    if (dist >= 10 && dist <= 40) {
      setRGB(0, 0, 255);
      int angleOffset = servoPos - SERVO_CENTER;
      
      if (dist < 12) {
        setRGB(255, 0, 0);
        stopMove();
      } else if (abs(angleOffset) <= 10) {
        forward();
      } else if (angleOffset > 10 && angleOffset <= 25) {
        turnLeft();
      } else if (angleOffset < -10 && angleOffset >= -25) {
        turnRight();
      } else if (angleOffset > 25) {
        leftSpin();
      } else {
        rightSpin();
      }
    } else {
      setRGB(255, 255, 0);
      stopMove();
      
      followServoAngle += followScanDirection * 10;
      if (followServoAngle >= 130) {
        followServoAngle = 130;
        followScanDirection = -1;
      } else if (followServoAngle <= 50) {
        followServoAngle = 50;
        followScanDirection = 1;
      }
      setServoTarget(followServoAngle);
    }
  }
}

//══════════════════════════════════════════════════════════════════════════════
// MODE MANAGEMENT - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void setMode(RobotMode newMode) {
  mode = newMode;
  stopMove();
  setServoTarget(SERVO_CENTER);
  rgbForMode();
}

void resetRobot() {
  speedVal = 160;
  lineThreshold = 500;
  setMode(MANUAL);
}

//══════════════════════════════════════════════════════════════════════════════
// IR COMMAND HANDLER - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void handleIR() {
  if (IrReceiver.decode()) {
    int cmd = IrReceiver.decodedIRData.command;
    
    if (cmd == CMD_RESET) {
      resetRobot();
    } else if (cmd == CMD_STOP) {
      stopMove();
    } else if (cmd == CMD_MODE_LINE) {
      setMode(LINE);
    } else if (cmd == CMD_MODE_OBSTACLE) {
      setMode(OBSTACLE);
    } else if (cmd == CMD_MODE_FOLLOW) {
      setMode(FOLLOW);
    } else if (cmd == CMD_THRESH_UP) {
      lineThreshold += 50;
    } else if (cmd == CMD_THRESH_DOWN) {
      lineThreshold -= 50;
    } else if (cmd == CMD_THRESH_RESET) {
      lineThreshold = 500;
    } else if (cmd == CMD_SPEED_UP) {
      speedVal += 10;
      if (speedVal > 255) speedVal = 255;
    } else if (cmd == CMD_SPEED_DOWN) {
      speedVal -= 10;
      if (speedVal < 100) speedVal = 100;
    } else if (cmd == CMD_SPEED_RESET) {
      speedVal = 160;
    } else if (mode == MANUAL) {
      if (cmd == CMD_FORWARD) forward();
      else if (cmd == CMD_BACKWARD) backward();
      else if (cmd == CMD_LEFT) leftSpin();
      else if (cmd == CMD_RIGHT) rightSpin();
    }
    
    IrReceiver.resume();
  }
}

//══════════════════════════════════════════════════════════════════════════════
// SETUP - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  
  pinMode(STBY, OUTPUT);
  pinMode(PWM_R, OUTPUT);
  pinMode(PWM_L, OUTPUT);
  pinMode(DIR_R, OUTPUT);
  pinMode(DIR_L, OUTPUT);
  digitalWrite(STBY, HIGH);
  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  pinMode(LINE_L, INPUT);
  pinMode(LINE_M, INPUT);
  pinMode(LINE_R, INPUT);
  
  head.attach(SERVO_PIN);
  head.write(SERVO_CENTER);
  servoPos = SERVO_CENTER;
  
  rgb.begin();
  rgb.setBrightness(50);
  
  IrReceiver.begin(IR_PIN);
  
  setMode(MANUAL);
  
  Serial.println("ELEGOO Robot V4.0 - FINAL CODE");
  Serial.println("READY!");
}

//══════════════════════════════════════════════════════════════════════════════
// MAIN LOOP - FINAL CODE
//══════════════════════════════════════════════════════════════════════════════
void loop() {
  updateServo();
  
  handleIR();
  
  if (mode == LINE) lineMode();
  else if (mode == OBSTACLE) obstacleMode();
  else if (mode == FOLLOW) followMode();
}
