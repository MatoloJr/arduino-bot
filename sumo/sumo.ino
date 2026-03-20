/*
 * SUMO WRESTLING ROBOT - 2-WHEEL BLUETOOTH CAR
 * Optimized for Robot Sumo Competition
 * 
 * ==================================================================
 * SUMO ROBOT FEATURES:
 * ==================================================================
 * - MAXIMUM POWER MODE: 100% speed for aggressive pushing
 * - INSTANT RESPONSE: Zero acceleration delay for quick reactions
 * - RAMMING MODE: Full-speed forward attacks
 * - QUICK TURNS: Instant direction changes for maneuvering
 * - DEFENSIVE RETREAT: Quick backward escapes
 * - SPIN ATTACK: Rapid spinning to find opponent
 * - NO BRAKING DELAY: Instant direction reversal for combat
 * 
 * SUMO STRATEGY CONTROLS:
 * - Forward: Aggressive ram attack
 * - Backward: Quick retreat/defense
 * - Left/Right: Quick turning to track opponent
 * - Combined moves for advanced tactics
 * 
 * ==================================================================
 * SUMO RULES COMPATIBILITY:
 * ==================================================================
 * - Designed for standard sumo ring (154cm diameter / 5ft)
 * - Maximum aggression and pushing power
 * - Quick directional changes
 * - Optimized for pushing opponents out of ring
 * - Fast reaction time for edge detection (if sensors added)
 * 
 * ==================================================================
 * HARDWARE COMPONENTS:
 * ==================================================================
 * - Arduino Uno
 * - L298N Dual H-Bridge Motor Driver
 * - 2 DC Motors (High torque recommended for sumo)
 * - HC-05 Bluetooth Module
 * - 12V Battery (Fully charged - critical for power)
 * - Optional: IR sensors for line detection
 * - Optional: Ultrasonic sensor for opponent detection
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
 *   ENA  -> Arduino Pin 9  (PWM - Full power)
 *   ENB  -> Arduino Pin 10 (PWM - Full power)
 *   GND  -> Arduino GND
 *   +5V  -> Arduino VIN
 * 
 * L298N Motor Outputs:
 *   OUT1 & OUT2 -> Left Wheel Motor
 *   OUT3 & OUT4 -> Right Wheel Motor
 * 
 * L298N Power Input:
 *   +12V -> 12V Battery Positive (MUST be fully charged!)
 *   GND  -> 12V Battery Negative
 * 
 * HC-05 Bluetooth Module:
 *   VCC -> Arduino 5V
 *   GND -> Arduino GND
 *   TXD -> Arduino Pin 2
 *   RXD -> Arduino Pin 3
 * 
 * ==================================================================
 * SUMO COMBAT COMMANDS:
 * ==================================================================
 * F = RAM ATTACK (Full speed forward)
 * B = RETREAT (Full speed backward)
 * L = TURN LEFT (Quick spin)
 * R = TURN RIGHT (Quick spin)
 * S = STOP (Defensive stance)
 * 
 * ADVANCED TACTICS:
 * - Hold F: Continuous pushing attack
 * - Tap F rapidly: Ramming attacks
 * - F then L/R: Angled attacks
 * - B then L/R: Defensive repositioning
 * - Rapid L-R-L-R: Spin search pattern
 * 
 * ==================================================================
 * SUMO TIPS:
 * ==================================================================
 * - Keep battery fully charged for maximum power
 * - Lower center of gravity = harder to push
 * - Add weight to increase pushing force
 * - Use wide, grippy wheels for traction
 * - Practice quick button combinations
 * - Attack from angles, not head-on
 * - Use spin moves to find opponent's weak side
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

// ==================== SUMO POWER CONFIGURATION ====================
// MAXIMUM POWER - NO COMPROMISES IN SUMO!
const int FULL_POWER = 255;         // 100% PWM - Maximum pushing force
const int RAM_SPEED = 255;          // Full power ramming attacks
const int TURN_SPEED = 255;         // Full power turns for quick response
const int RETREAT_SPEED = 255;      // Full power retreat

// Combat state
int leftMotorSpeed = 0;
int rightMotorSpeed = 0;

// ==================== COMBAT STATE ====================
enum SumoState {
  DEFENSIVE_STANCE,    // Stopped, ready to react
  RAM_ATTACK,          // Full speed forward push
  RETREAT,             // Full speed backward
  SPIN_LEFT,           // Quick left spin
  SPIN_RIGHT,          // Quick right spin
  SEARCH_PATTERN       // Spinning to find opponent
};

SumoState currentState = DEFENSIVE_STANCE;
unsigned long lastCommandTime = 0;
const unsigned long commandTimeout = 500; // Auto-stop if no command (safety)

SoftwareSerial bluetooth(BT_RX, BT_TX);

// ==================== FUNCTION PROTOTYPES ====================
void processCommand(char cmd);
void executeRamAttack();
void executeRetreat();
void executeSpinLeft();
void executeSpinRight();
void executeDefensiveStance();
void setMotorPower(int leftSpeed, int rightSpeed);
void stopAllMotors();
void printSumoStatus();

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
  Serial.println("    ⚔️  SUMO WRESTLING ROBOT  ⚔️");
  Serial.println("       MAXIMUM COMBAT MODE");
  Serial.println("========================================");
  Serial.println("Power Level: 100% (FULL POWER)");
  Serial.println("Response Time: INSTANT");
  Serial.println("Combat Status: READY TO FIGHT!");
  Serial.println("========================================");
  Serial.println("CONTROLS:");
  Serial.println("  F = RAM ATTACK");
  Serial.println("  B = RETREAT");
  Serial.println("  L = SPIN LEFT");
  Serial.println("  R = SPIN RIGHT");
  Serial.println("  S = DEFENSIVE STANCE");
  Serial.println("========================================");
  Serial.println("⚡ ALL SYSTEMS ARMED ⚡");
  Serial.println("========================================");
  
  executeDefensiveStance();
  
  // Test motors on startup
  Serial.println("🔧 TESTING MOTORS...");
  delay(1000);
  
  // Test forward
  Serial.println("Testing FORWARD...");
  digitalWrite(LEFT_MOTOR_IN1, HIGH);
  digitalWrite(LEFT_MOTOR_IN2, LOW);
  digitalWrite(RIGHT_MOTOR_IN3, HIGH);
  digitalWrite(RIGHT_MOTOR_IN4, LOW);
  analogWrite(LEFT_MOTOR_ENA, 255);
  analogWrite(RIGHT_MOTOR_ENB, 255);
  delay(1000);
  stopAllMotors();
  delay(500);
  
  // Test backward
  Serial.println("Testing BACKWARD...");
  digitalWrite(LEFT_MOTOR_IN1, LOW);
  digitalWrite(LEFT_MOTOR_IN2, HIGH);
  digitalWrite(RIGHT_MOTOR_IN3, LOW);
  digitalWrite(RIGHT_MOTOR_IN4, HIGH);
  analogWrite(LEFT_MOTOR_ENA, 255);
  analogWrite(RIGHT_MOTOR_ENB, 255);
  delay(1000);
  stopAllMotors();
  
  Serial.println("✅ MOTOR TEST COMPLETE");
  Serial.println("========================================");
}

// ==================== MAIN COMBAT LOOP ====================
void loop() {
  // Process Bluetooth commands
  if (bluetooth.available() > 0) {
    char cmd = bluetooth.read();
    processCommand(cmd);
    lastCommandTime = millis();
  }
  
  // Safety timeout - stop if no commands received
  if (millis() - lastCommandTime > commandTimeout && currentState != DEFENSIVE_STANCE) {
    Serial.println("⚠️ TIMEOUT - DEFENSIVE STANCE");
    executeDefensiveStance();
  }
}

// ==================== COMMAND PROCESSING ====================
void processCommand(char cmd) {
  Serial.print("⚔️ COMMAND: ");
  Serial.println(cmd);
  
  switch (cmd) {
    case 'F':
    case 'f':
      executeRamAttack();
      break;
      
    case 'B':
    case 'b':
      executeRetreat();
      break;
      
    case 'L':
    case 'l':
      executeSpinLeft();
      break;
      
    case 'R':
    case 'r':
      executeSpinRight();
      break;
      
    case 'S':
    case 's':
      executeDefensiveStance();
      break;
      
    // Secret combo moves
    case 'G':
    case 'g':
      // Forward-Left attack angle
      setMotorPower(FULL_POWER * 0.6, FULL_POWER);
      currentState = RAM_ATTACK;
      Serial.println("💥 ANGLED ATTACK LEFT");
      break;
      
    case 'I':
    case 'i':
      // Forward-Right attack angle
      setMotorPower(FULL_POWER, FULL_POWER * 0.6);
      currentState = RAM_ATTACK;
      Serial.println("💥 ANGLED ATTACK RIGHT");
      break;
      
    default:
      Serial.println("❌ UNKNOWN COMMAND");
      break;
  }
}

// ==================== RAM ATTACK ====================
void executeRamAttack() {
  currentState = RAM_ATTACK;
  
  // Both motors FULL POWER forward
  digitalWrite(LEFT_MOTOR_IN1, HIGH);
  digitalWrite(LEFT_MOTOR_IN2, LOW);
  digitalWrite(RIGHT_MOTOR_IN3, HIGH);
  digitalWrite(RIGHT_MOTOR_IN4, LOW);
  
  setMotorPower(RAM_SPEED, RAM_SPEED);
  
  Serial.println("💥💥💥 RAM ATTACK! 💥💥💥");
  Serial.println("Power: 100% | Direction: FORWARD");
  Serial.println("Tactic: AGGRESSIVE PUSH");
}

// ==================== RETREAT ====================
void executeRetreat() {
  currentState = RETREAT;
  
  // Both motors FULL POWER backward
  digitalWrite(LEFT_MOTOR_IN1, LOW);
  digitalWrite(LEFT_MOTOR_IN2, HIGH);
  digitalWrite(RIGHT_MOTOR_IN3, LOW);
  digitalWrite(RIGHT_MOTOR_IN4, HIGH);
  
  setMotorPower(RETREAT_SPEED, RETREAT_SPEED);
  
  Serial.println("🛡️ TACTICAL RETREAT 🛡️");
  Serial.println("Power: 100% | Direction: BACKWARD");
  Serial.println("Tactic: DEFENSIVE REPOSITIONING");
}

// ==================== SPIN LEFT ====================
void executeSpinLeft() {
  currentState = SPIN_LEFT;
  
  // Left motor backward, Right motor forward (spin left)
  digitalWrite(LEFT_MOTOR_IN1, LOW);
  digitalWrite(LEFT_MOTOR_IN2, HIGH);
  digitalWrite(RIGHT_MOTOR_IN3, HIGH);
  digitalWrite(RIGHT_MOTOR_IN4, LOW);
  
  setMotorPower(TURN_SPEED, TURN_SPEED);
  
  Serial.println("🌀 SPIN LEFT 🌀");
  Serial.println("Power: 100% | Direction: ROTATING LEFT");
  Serial.println("Tactic: QUICK POSITION CHANGE");
}

// ==================== SPIN RIGHT ====================
void executeSpinRight() {
  currentState = SPIN_RIGHT;
  
  // Left motor forward, Right motor backward (spin right)
  digitalWrite(LEFT_MOTOR_IN1, HIGH);
  digitalWrite(LEFT_MOTOR_IN2, LOW);
  digitalWrite(RIGHT_MOTOR_IN3, LOW);
  digitalWrite(RIGHT_MOTOR_IN4, HIGH);
  
  setMotorPower(TURN_SPEED, TURN_SPEED);
  
  Serial.println("🌀 SPIN RIGHT 🌀");
  Serial.println("Power: 100% | Direction: ROTATING RIGHT");
  Serial.println("Tactic: QUICK POSITION CHANGE");
}

// ==================== DEFENSIVE STANCE ====================
void executeDefensiveStance() {
  currentState = DEFENSIVE_STANCE;
  stopAllMotors();
  
  Serial.println("🛡️ DEFENSIVE STANCE 🛡️");
  Serial.println("Status: READY TO REACT");
  Serial.println("Waiting for opponent move...");
  Serial.println("========================================");
}

// ==================== SET MOTOR POWER ====================
void setMotorPower(int leftSpeed, int rightSpeed) {
  leftMotorSpeed = constrain(leftSpeed, 0, 255);
  rightMotorSpeed = constrain(rightSpeed, 0, 255);
  
  analogWrite(LEFT_MOTOR_ENA, leftMotorSpeed);
  analogWrite(RIGHT_MOTOR_ENB, rightMotorSpeed);
  
  // Show power levels
  Serial.print("⚡ LEFT: ");
  Serial.print(leftMotorSpeed);
  Serial.print(" | RIGHT: ");
  Serial.println(rightMotorSpeed);
}

// ==================== STOP MOTORS ====================
void stopAllMotors() {
  digitalWrite(LEFT_MOTOR_IN1, LOW);
  digitalWrite(LEFT_MOTOR_IN2, LOW);
  digitalWrite(RIGHT_MOTOR_IN3, LOW);
  digitalWrite(RIGHT_MOTOR_IN4, LOW);
  analogWrite(LEFT_MOTOR_ENA, 0);
  analogWrite(RIGHT_MOTOR_ENB, 0);
  
  leftMotorSpeed = 0;
  rightMotorSpeed = 0;
}

// ==================== STATUS DISPLAY ====================
void printSumoStatus() {
  Serial.println("========================================");
  Serial.print("State: ");
  
  switch (currentState) {
    case DEFENSIVE_STANCE:
      Serial.println("🛡️ DEFENSIVE");
      break;
    case RAM_ATTACK:
      Serial.println("💥 ATTACKING");
      break;
    case RETREAT:
      Serial.println("🛡️ RETREATING");
      break;
    case SPIN_LEFT:
      Serial.println("🌀 SPINNING LEFT");
      break;
    case SPIN_RIGHT:
      Serial.println("🌀 SPINNING RIGHT");
      break;
    case SEARCH_PATTERN:
      Serial.println("👁️ SEARCHING");
      break;
  }
  
  Serial.print("Left Motor: ");
  Serial.print(leftMotorSpeed);
  Serial.print(" | Right Motor: ");
  Serial.println(rightMotorSpeed);
  Serial.println("========================================");
}