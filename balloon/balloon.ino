/*
 * Smart Car Robotic System - Smart Braking System
 * 2-WHEEL BLUETOOTH ROBOT CAR
 * 
 * ==================================================================
 * SMART BRAKING FEATURES:
 * ==================================================================
 * - INTELLIGENT DIRECTION REVERSAL:
 *   • Moving Forward + Press Back = STOP (not reverse)
 *   • Stopped + Press Back = REVERSE
 *   • Moving Backward + Press Forward = STOP (not forward)
 *   • Stopped + Press Forward = FORWARD
 * 
 * - INTELLIGENT TURN REVERSAL:
 *   • Turning Left + Press Right = STOP
 *   • Stopped + Press Right = TURN RIGHT
 *   • Turning Right + Press Left = STOP
 *   • Stopped + Press Left = TURN LEFT
 * 
 * - SAFETY FEATURES:
 *   • Must fully stop before changing direction
 *   • Prevents sudden direction changes that could damage motors
 *   • Smooth transitions between all movements
 * 
 * ==================================================================
 * HARDWARE COMPONENTS:
 * ==================================================================
 * - Arduino Uno
 * - L298N Dual H-Bridge Motor Driver
 * - 2 DC Motors (Left wheel + Right wheel)
 * - HC-05 Bluetooth Module
 * - 12V Battery Power Supply
 * 
 * ==================================================================
 * WIRING CONNECTIONS:
 * ==================================================================
 * 
 * L298N Motor Driver to Arduino Uno:
 *   IN1  -> Arduino Pin 7
 *   IN2  -> Arduino Pin 6
 *   IN3  -> Arduino Pin 5
 *   IN4  -> Arduino Pin 4
 *   ENA  -> Arduino Pin 9
 *   ENB  -> Arduino Pin 10
 *   GND  -> Arduino GND
 *   +5V  -> Arduino VIN
 * 
 * L298N Motor Outputs:
 *   OUT1 & OUT2 -> Left Wheel Motor
 *   OUT3 & OUT4 -> Right Wheel Motor
 * 
 * L298N Power Input:
 *   +12V -> 12V Battery Positive
 *   GND  -> 12V Battery Negative
 * 
 * HC-05 Bluetooth Module:
 *   VCC -> Arduino 5V
 *   GND -> Arduino GND
 *   TXD -> Arduino Pin 2
 *   RXD -> Arduino Pin 3
 * 
 * ==================================================================
 * BLUETOOTH APP COMMANDS:
 * ==================================================================
 * F = Forward (or STOP if moving backward)
 * B = Backward (or STOP if moving forward)
 * L = Turn Left (or STOP if turning right)
 * R = Turn Right (or STOP if turning left)
 * S = Stop immediately
 */

#include <SoftwareSerial.h>

// ==================== PIN DEFINITIONS ====================
#define BT_RX 2
#define BT_TX 3
#define LEFT_MOTOR_IN1 7
#define LEFT_MOTOR_IN2 6
#define RIGHT_MOTOR_IN3 5
#define RIGHT_MOTOR_IN4 4
#define LEFT_MOTOR_ENA 9
#define RIGHT_MOTOR_ENB 10

// ==================== SPEED CONFIGURATION ====================
int currentSpeed = 0;
int targetSpeed = 0;
const int maxSpeed = 128;           // 50% max speed
const int maxTurnSpeed = 128;       // Turn speed matches forward/back
const int minSpeed = 0;

// Acceleration parameters (scaled to 50%)
const int torqueBoostSpeed = 90;
const int accelPhase1Rate = 13;
const int accelPhase2Rate = 8;
const int accelPhase3Rate = 4;
const int decelRate = 24;
const int updateDelay = 3;

// Torque boost
bool torqueBoostActive = false;
unsigned long torqueBoostStartTime = 0;
const unsigned long torqueBoostDuration = 100;

// ==================== ROBOT STATE ====================
enum MovementState {
  STOPPED,
  MOVING_FORWARD,
  MOVING_BACKWARD,
  TURNING_LEFT,
  TURNING_RIGHT,
  BRAKING  // New state for active braking
};

MovementState currentState = STOPPED;
MovementState pendingState = STOPPED;  // State to enter after braking
bool isBraking = false;
unsigned long lastUpdate = 0;

SoftwareSerial bluetooth(BT_RX, BT_TX);

// ==================== FUNCTION PROTOTYPES ====================
void processCommand(char cmd);
void updateSpeed();
void setDirection(MovementState state);
void applySpeed();
void stopMotors();
void activateTorqueBoost();
void initiateBraking(MovementState nextState);
int calculateAccelRate();
bool isOppositeDirection(MovementState current, MovementState requested);

// ==================== SETUP ====================
void setup() {
  pinMode(LEFT_MOTOR_IN1, OUTPUT);
  pinMode(LEFT_MOTOR_IN2, OUTPUT);
  pinMode(RIGHT_MOTOR_IN3, OUTPUT);
  pinMode(RIGHT_MOTOR_IN4, OUTPUT);
  pinMode(LEFT_MOTOR_ENA, OUTPUT);
  pinMode(RIGHT_MOTOR_ENB, OUTPUT);
  
  bluetooth.begin(9600);
  Serial.begin(9600);
  
  Serial.println("========================================");
  Serial.println("  SMART BRAKING SYSTEM");
  Serial.println("  2-Wheel Bluetooth Robot Car");
  Serial.println("========================================");
  Serial.println("Features:");
  Serial.println("- Press opposite direction to STOP");
  Serial.println("- Press again to move in new direction");
  Serial.println("- Safe motor protection");
  Serial.println("- Smooth direction changes");
  Serial.println("========================================");
  Serial.println("Status: READY");
  Serial.println("========================================");
  
  stopMotors();
}

// ==================== MAIN LOOP ====================
void loop() {
  if (bluetooth.available() > 0) {
    char cmd = bluetooth.read();
    processCommand(cmd);
  }
  
  updateSpeed();
}

// ==================== COMMAND PROCESSING WITH SMART BRAKING ====================
void processCommand(char cmd) {
  Serial.print("Command: ");
  Serial.println(cmd);
  
  MovementState requestedState = STOPPED;
  
  // Determine requested state from command
  switch (cmd) {
    case 'F':
    case 'f':
      requestedState = MOVING_FORWARD;
      break;
      
    case 'B':
    case 'b':
      requestedState = MOVING_BACKWARD;
      break;
      
    case 'L':
    case 'l':
      requestedState = TURNING_LEFT;
      break;
      
    case 'R':
    case 'r':
      requestedState = TURNING_RIGHT;
      break;
      
    case 'S':
    case 's':
      // Immediate stop command
      targetSpeed = minSpeed;
      isBraking = false;
      torqueBoostActive = false;
      Serial.println(">> IMMEDIATE STOP");
      return;
      
    default:
      return;
  }
  
  // SMART BRAKING LOGIC
  if (currentState == STOPPED) {
    // Robot is stopped - allow any new movement
    currentState = requestedState;
    targetSpeed = (requestedState == TURNING_LEFT || requestedState == TURNING_RIGHT) 
                  ? maxTurnSpeed : maxSpeed;
    setDirection(requestedState);
    activateTorqueBoost();
    
    Serial.print(">> STARTING: ");
    printStateName(requestedState);
    
  } else if (isOppositeDirection(currentState, requestedState)) {
    // Opposite direction pressed - STOP first
    Serial.print(">> BRAKING from ");
    printStateName(currentState);
    Serial.print(" (will ");
    printStateName(requestedState);
    Serial.println(" when stopped)");
    
    initiateBraking(requestedState);
    
  } else if (currentState == requestedState) {
    // Same direction pressed - maintain or boost speed
    targetSpeed = (requestedState == TURNING_LEFT || requestedState == TURNING_RIGHT) 
                  ? maxTurnSpeed : maxSpeed;
    Serial.println(">> MAINTAINING DIRECTION");
    
  } else {
    // Different non-opposite direction - stop first for safety
    Serial.println(">> STOPPING for direction change");
    initiateBraking(requestedState);
  }
}

// ==================== CHECK IF DIRECTIONS ARE OPPOSITE ====================
bool isOppositeDirection(MovementState current, MovementState requested) {
  if (current == MOVING_FORWARD && requested == MOVING_BACKWARD) return true;
  if (current == MOVING_BACKWARD && requested == MOVING_FORWARD) return true;
  if (current == TURNING_LEFT && requested == TURNING_RIGHT) return true;
  if (current == TURNING_RIGHT && requested == TURNING_LEFT) return true;
  return false;
}

// ==================== INITIATE BRAKING ====================
void initiateBraking(MovementState nextState) {
  isBraking = true;
  pendingState = nextState;
  targetSpeed = minSpeed;
  torqueBoostActive = false;
  currentState = BRAKING;
}

// ==================== TORQUE BOOST ====================
void activateTorqueBoost() {
  if (currentSpeed < torqueBoostSpeed) {
    currentSpeed = torqueBoostSpeed;
    applySpeed();
    torqueBoostActive = true;
    torqueBoostStartTime = millis();
    Serial.println("   [TORQUE BOOST ACTIVE]");
  }
}

// ==================== SPEED UPDATE ====================
void updateSpeed() {
  if (millis() - lastUpdate < updateDelay) {
    return;
  }
  lastUpdate = millis();
  
  // Deactivate torque boost after duration
  if (torqueBoostActive && (millis() - torqueBoostStartTime > torqueBoostDuration)) {
    torqueBoostActive = false;
  }
  
  // ACCELERATION
  if (currentSpeed < targetSpeed) {
    int accelRate = calculateAccelRate();
    currentSpeed += accelRate;
    
    if (currentSpeed > targetSpeed) {
      currentSpeed = targetSpeed;
    }
    
    applySpeed();
    printSpeedStatus();
  }
  // DECELERATION (including braking)
  else if (currentSpeed > targetSpeed) {
    currentSpeed -= decelRate;
    
    if (currentSpeed < targetSpeed) {
      currentSpeed = targetSpeed;
    }
    
    applySpeed();
    printSpeedStatus();
    
    // Check if fully stopped
    if (currentSpeed == 0) {
      stopMotors();
      
      if (isBraking && pendingState != STOPPED) {
        // Braking complete - start pending movement
        Serial.print(">> STOPPED - Now starting: ");
        printStateName(pendingState);
        
        currentState = pendingState;
        targetSpeed = (pendingState == TURNING_LEFT || pendingState == TURNING_RIGHT) 
                      ? maxTurnSpeed : maxSpeed;
        setDirection(pendingState);
        activateTorqueBoost();
        
        isBraking = false;
        pendingState = STOPPED;
        
      } else {
        // Normal stop
        currentState = STOPPED;
        isBraking = false;
        Serial.println("Status: STOPPED");
        Serial.println("========================================");
      }
    }
  }
}

// ==================== CALCULATE ACCELERATION RATE ====================
int calculateAccelRate() {
  if (currentSpeed < 90) {
    return accelPhase1Rate;
  } else if (currentSpeed < 115) {
    return accelPhase2Rate;
  } else {
    return accelPhase3Rate;
  }
}

// ==================== MOTOR DIRECTION ====================
void setDirection(MovementState state) {
  switch (state) {
    case MOVING_FORWARD:
      digitalWrite(LEFT_MOTOR_IN1, HIGH);
      digitalWrite(LEFT_MOTOR_IN2, LOW);
      digitalWrite(RIGHT_MOTOR_IN3, HIGH);
      digitalWrite(RIGHT_MOTOR_IN4, LOW);
      break;
      
    case MOVING_BACKWARD:
      digitalWrite(LEFT_MOTOR_IN1, LOW);
      digitalWrite(LEFT_MOTOR_IN2, HIGH);
      digitalWrite(RIGHT_MOTOR_IN3, LOW);
      digitalWrite(RIGHT_MOTOR_IN4, HIGH);
      break;
      
    case TURNING_LEFT:
      digitalWrite(LEFT_MOTOR_IN1, LOW);
      digitalWrite(LEFT_MOTOR_IN2, HIGH);
      digitalWrite(RIGHT_MOTOR_IN3, HIGH);
      digitalWrite(RIGHT_MOTOR_IN4, LOW);
      break;
      
    case TURNING_RIGHT:
      digitalWrite(LEFT_MOTOR_IN1, HIGH);
      digitalWrite(LEFT_MOTOR_IN2, LOW);
      digitalWrite(RIGHT_MOTOR_IN3, LOW);
      digitalWrite(RIGHT_MOTOR_IN4, HIGH);
      break;
      
    default:
      stopMotors();
      break;
  }
}

// ==================== APPLY SPEED ====================
void applySpeed() {
  analogWrite(LEFT_MOTOR_ENA, currentSpeed);
  analogWrite(RIGHT_MOTOR_ENB, currentSpeed);
}

// ==================== STOP MOTORS ====================
void stopMotors() {
  digitalWrite(LEFT_MOTOR_IN1, LOW);
  digitalWrite(LEFT_MOTOR_IN2, LOW);
  digitalWrite(RIGHT_MOTOR_IN3, LOW);
  digitalWrite(RIGHT_MOTOR_IN4, LOW);
  analogWrite(LEFT_MOTOR_ENA, 0);
  analogWrite(RIGHT_MOTOR_ENB, 0);
  currentSpeed = 0;
}

// ==================== PRINT STATE NAME ====================
void printStateName(MovementState state) {
  switch (state) {
    case MOVING_FORWARD:
      Serial.print("FORWARD");
      break;
    case MOVING_BACKWARD:
      Serial.print("BACKWARD");
      break;
    case TURNING_LEFT:
      Serial.print("LEFT");
      break;
    case TURNING_RIGHT:
      Serial.print("RIGHT");
      break;
    case STOPPED:
      Serial.print("STOPPED");
      break;
    case BRAKING:
      Serial.print("BRAKING");
      break;
  }
}

// ==================== STATUS DISPLAY ====================
void printSpeedStatus() {
  Serial.print("Speed: ");
  
  int bars = map(currentSpeed, 0, maxSpeed, 0, 25);
  Serial.print("[");
  for (int i = 0; i < 25; i++) {
    if (i < bars) {
      Serial.print("█");
    } else {
      Serial.print("░");
    }
  }
  Serial.print("] ");
  
  Serial.print(currentSpeed);
  Serial.print("/");
  Serial.print(maxSpeed);
  Serial.print(" (");
  Serial.print(map(currentSpeed, 0, maxSpeed, 0, 100));
  Serial.print("%)");
  
  if (currentSpeed < 90) {
    Serial.print(" [TORQUE]");
  } else if (currentSpeed < 115) {
    Serial.print(" [ACCEL]");
  } else {
    Serial.print(" [MAX]");
  }
  
  if (torqueBoostActive) {
    Serial.print(" ⚡");
  }
  
  if (isBraking) {
    Serial.print(" 🛑BRAKING");
  }
  
  Serial.println();
}