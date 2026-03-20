/*
 * Smart Car Robotic System - Progressive Acceleration Control
 * 4-WHEEL BLUETOOTH ROBOT CAR
 * 
 * ==================================================================
 * FEATURES:
 * ==================================================================
 * - Hold Forward/Backward buttons to gradually accelerate to max speed
 * - Release buttons to gradually decelerate to stop
 * - Smooth acceleration and deceleration for better control
 * - Instant full-speed turning (Left/Right)
 * - Real-time speed monitoring via Serial Monitor
 * 
 * ==================================================================
 * HARDWARE COMPONENTS:
 * ==================================================================
 * - Arduino Uno
 * - L298N Dual H-Bridge Motor Driver
 * - 4 DC Motors (2 Left side + 2 Right side)
 * - HC-05 Bluetooth Module
 * - 12V Battery Power Supply
 * 
 * ==================================================================
 * WIRING CONNECTIONS:
 * ==================================================================
 * 
 * L298N Motor Driver to Arduino Uno:
 *   IN1  -> Arduino Pin 7  (Left motors direction A)
 *   IN2  -> Arduino Pin 6  (Left motors direction B)
 *   IN3  -> Arduino Pin 5  (Right motors direction A)
 *   IN4  -> Arduino Pin 4  (Right motors direction B)
 *   ENA  -> Arduino Pin 9  (Left motors speed - PWM)
 *   ENB  -> Arduino Pin 10 (Right motors speed - PWM)
 *   GND  -> Arduino GND
 *   +5V  -> Arduino VIN (to power Arduino from L298N)
 * 
 * L298N Motor Outputs:
 *   OUT1 & OUT2 -> Left Side Motors (Front Left + Rear Left in parallel)
 *   OUT3 & OUT4 -> Right Side Motors (Front Right + Rear Right in parallel)
 * 
 * Motor Wiring Options:
 *   OPTION 1: Wire motors in parallel directly to L298N outputs
 *     - Connect Front Left + Rear Left motors to OUT1 & OUT2
 *     - Connect Front Right + Rear Right motors to OUT3 & OUT4
 *   
 *   OPTION 2: Use terminal blocks for cleaner connections
 *     - OUT1 & OUT2 -> Terminal Block -> Both Left Motors
 *     - OUT3 & OUT4 -> Terminal Block -> Both Right Motors
 * 
 * L298N Power Input:
 *   +12V -> 12V Battery Positive Terminal
 *   GND  -> 12V Battery Negative Terminal
 * 
 * HC-05 Bluetooth Module to Arduino Uno:
 *   VCC -> Arduino 5V
 *   GND -> Arduino GND
 *   TXD -> Arduino Pin 2 (Software Serial RX)
 *   RXD -> Arduino Pin 3 (Software Serial TX)
 * 
 * IMPORTANT NOTES:
 * - Remove ENA and ENB jumpers on L298N and wire to Arduino pins 9 & 10
 * - All 4 motors are controlled as 2 groups (Left side + Right side)
 * - Wire motors with correct polarity so they spin in same direction
 * - Test each motor individually first to verify correct wiring
 * - Make sure 12V battery can handle current draw of 4 motors
 * - HC-05 uses pins 2 & 3 so you can upload code without disconnecting
 * 
 * ==================================================================
 * BLUETOOTH APP COMMANDS:
 * ==================================================================
 * F or f = Move Forward (hold to accelerate)
 * B or b = Move Backward (hold to accelerate)
 * L or l = Turn Left (instant full speed)
 * R or r = Turn Right (instant full speed)
 * S or s = Stop (decelerate to zero)
 * 
 * ==================================================================
 * SETUP INSTRUCTIONS:
 * ==================================================================
 * 1. Wire all components as shown above
 * 2. Test motor directions individually (see testing section below)
 * 3. Upload this code to Arduino Uno
 * 4. Power on the robot (12V battery connected)
 * 5. Download "Bluetooth RC Controller" app on your phone
 * 6. Pair phone with HC-05 (Password: 1234 or 0000)
 * 7. Connect to HC-05 in the app
 * 8. Use the 4-button interface to control
 * 9. Hold Forward/Back buttons to accelerate!
 * 
 * ==================================================================
 * MOTOR TESTING:
 * ==================================================================
 * To test if motors are wired correctly:
 * 1. Upload code and open Serial Monitor
 * 2. Send 'F' command - all 4 wheels should move forward
 * 3. If any wheel spins backward, swap its wire connections
 * 4. Test 'B' command - all 4 wheels should move backward
 * 5. Test 'L' and 'R' for proper turning
 * 
 * ==================================================================
 * CUSTOMIZATION:
 * ==================================================================
 * Adjust these values below to change acceleration behavior:
 * - accelRate: Higher = faster acceleration (default: 5)
 * - decelRate: Higher = faster braking (default: 8)
 * - accelDelay: Lower = smoother updates (default: 20ms)
 * - maxSpeed: Maximum motor speed (default: 255 - full power)
 * 
 */

#include <SoftwareSerial.h>

// ==================== PIN DEFINITIONS ====================
// Bluetooth Communication Pins
#define BT_RX 2  // Connect to HC-05 TX pin
#define BT_TX 3  // Connect to HC-05 RX pin

// Motor Control Pins (4 wheels controlled as 2 groups)
#define LEFT_MOTORS_IN1 7   // Left side motors forward (Front Left + Rear Left)
#define LEFT_MOTORS_IN2 6   // Left side motors backward
#define RIGHT_MOTORS_IN3 5  // Right side motors forward (Front Right + Rear Right)
#define RIGHT_MOTORS_IN4 4  // Right side motors backward
#define LEFT_MOTORS_ENA 9   // Left side motors speed control (PWM)
#define RIGHT_MOTORS_ENB 10 // Right side motors speed control (PWM)

// ==================== SPEED CONFIGURATION ====================
int currentSpeed = 0;           // Current motor speed (0-255)
int targetSpeed = 0;            // Target speed to reach
const int maxSpeed = 255;       // Maximum speed (full power)
const int minSpeed = 0;         // Minimum speed (stopped)
const int accelRate = 5;        // Acceleration rate (increase per cycle)
const int decelRate = 8;        // Deceleration rate (decrease per cycle)
const int accelDelay = 20;      // Milliseconds between speed updates

// ==================== ROBOT STATE ====================
enum MovementState {
  STOPPED,
  MOVING_FORWARD,
  MOVING_BACKWARD,
  TURNING_LEFT,
  TURNING_RIGHT
};

MovementState currentState = STOPPED;
unsigned long lastSpeedUpdate = 0;

// ==================== BLUETOOTH SETUP ====================
SoftwareSerial bluetooth(BT_RX, BT_TX);

// ==================== FUNCTION PROTOTYPES ====================
void processBluetoothCommand(char command);
void updateMotorSpeed();
void setMotorDirection(MovementState state);
void applySpeedToMotors();
void stopAllMotors();
void printStatus();

// ==================== ARDUINO SETUP ====================
void setup() {
  // Initialize all motor control pins as outputs
  pinMode(LEFT_MOTORS_IN1, OUTPUT);
  pinMode(LEFT_MOTORS_IN2, OUTPUT);
  pinMode(RIGHT_MOTORS_IN3, OUTPUT);
  pinMode(RIGHT_MOTORS_IN4, OUTPUT);
  pinMode(LEFT_MOTORS_ENA, OUTPUT);
  pinMode(RIGHT_MOTORS_ENB, OUTPUT);
  
  // Initialize Bluetooth communication at 9600 baud
  bluetooth.begin(9600);
  
  // Initialize hardware serial for debugging (optional)
  Serial.begin(9600);
  
  // Print startup message
  Serial.println("========================================");
  Serial.println("  4-WHEEL BLUETOOTH ROBOT CAR");
  Serial.println("  Progressive Speed Control System");
  Serial.println("========================================");
  Serial.println("Status: READY");
  Serial.println("Configuration: 4 Motors (2 Left + 2 Right)");
  Serial.println("Waiting for Bluetooth commands...");
  Serial.println("Hold Forward/Back to accelerate");
  Serial.println("Release button to decelerate");
  Serial.println("========================================");
  
  // Ensure motors are stopped at startup
  stopAllMotors();
}

// ==================== MAIN LOOP ====================
void loop() {
  // Check for incoming Bluetooth commands
  if (bluetooth.available() > 0) {
    char command = bluetooth.read();
    processBluetoothCommand(command);
  }
  
  // Continuously update motor speed (acceleration/deceleration)
  updateMotorSpeed();
}

// ==================== COMMAND PROCESSING ====================
void processBluetoothCommand(char command) {
  // Echo command to Serial Monitor for debugging
  Serial.print("Received Command: ");
  Serial.println(command);
  
  switch (command) {
    case 'F':
    case 'f':
      // FORWARD - Set target to maximum speed
      currentState = MOVING_FORWARD;
      targetSpeed = maxSpeed;
      setMotorDirection(MOVING_FORWARD);
      Serial.println("Action: ACCELERATING FORWARD (4 wheels)");
      break;
      
    case 'B':
    case 'b':
      // BACKWARD - Set target to maximum speed
      currentState = MOVING_BACKWARD;
      targetSpeed = maxSpeed;
      setMotorDirection(MOVING_BACKWARD);
      Serial.println("Action: ACCELERATING BACKWARD (4 wheels)");
      break;
      
    case 'L':
    case 'l':
      // LEFT TURN - Instant full-speed turn
      currentState = TURNING_LEFT;
      currentSpeed = maxSpeed;
      targetSpeed = maxSpeed;
      setMotorDirection(TURNING_LEFT);
      applySpeedToMotors();
      Serial.println("Action: TURNING LEFT (Full Speed)");
      break;
      
    case 'R':
    case 'r':
      // RIGHT TURN - Instant full-speed turn
      currentState = TURNING_RIGHT;
      currentSpeed = maxSpeed;
      targetSpeed = maxSpeed;
      setMotorDirection(TURNING_RIGHT);
      applySpeedToMotors();
      Serial.println("Action: TURNING RIGHT (Full Speed)");
      break;
      
    case 'S':
    case 's':
      // STOP - Begin deceleration to zero
      targetSpeed = minSpeed;
      Serial.println("Action: DECELERATING TO STOP");
      break;
      
    default:
      // Unknown command - treat as stop
      targetSpeed = minSpeed;
      Serial.print("Unknown Command: ");
      Serial.println(command);
      break;
  }
}

// ==================== SPEED UPDATE (ACCELERATION/DECELERATION) ====================
void updateMotorSpeed() {
  // Only update speed at specified intervals (accelDelay)
  if (millis() - lastSpeedUpdate < accelDelay) {
    return;
  }
  lastSpeedUpdate = millis();
  
  // ACCELERATION: Gradually increase speed toward target
  if (currentSpeed < targetSpeed) {
    currentSpeed += accelRate;
    
    // Don't exceed target speed
    if (currentSpeed > targetSpeed) {
      currentSpeed = targetSpeed;
    }
    
    applySpeedToMotors();
    printStatus();
  }
  // DECELERATION: Gradually decrease speed toward target
  else if (currentSpeed > targetSpeed) {
    currentSpeed -= decelRate;
    
    // Don't go below target speed
    if (currentSpeed < targetSpeed) {
      currentSpeed = targetSpeed;
    }
    
    applySpeedToMotors();
    printStatus();
    
    // When fully stopped, ensure motors are completely off
    if (currentSpeed == 0) {
      stopAllMotors();
      currentState = STOPPED;
      Serial.println("Status: STOPPED (All 4 wheels)");
      Serial.println("========================================");
    }
  }
}

// ==================== MOTOR DIRECTION CONTROL ====================
void setMotorDirection(MovementState state) {
  switch (state) {
    case MOVING_FORWARD:
      // All 4 wheels rotate forward
      // Left side motors forward
      digitalWrite(LEFT_MOTORS_IN1, HIGH);
      digitalWrite(LEFT_MOTORS_IN2, LOW);
      // Right side motors forward
      digitalWrite(RIGHT_MOTORS_IN3, HIGH);
      digitalWrite(RIGHT_MOTORS_IN4, LOW);
      break;
      
    case MOVING_BACKWARD:
      // All 4 wheels rotate backward
      // Left side motors backward
      digitalWrite(LEFT_MOTORS_IN1, LOW);
      digitalWrite(LEFT_MOTORS_IN2, HIGH);
      // Right side motors backward
      digitalWrite(RIGHT_MOTORS_IN3, LOW);
      digitalWrite(RIGHT_MOTORS_IN4, HIGH);
      break;
      
    case TURNING_LEFT:
      // Left side motors stop/reverse, right side motors forward (spin turn)
      // For tighter turns: left motors backward
      digitalWrite(LEFT_MOTORS_IN1, LOW);
      digitalWrite(LEFT_MOTORS_IN2, LOW);  // Change to HIGH for sharper turn (reverse left side)
      // Right side motors forward
      digitalWrite(RIGHT_MOTORS_IN3, HIGH);
      digitalWrite(RIGHT_MOTORS_IN4, LOW);
      break;
      
    case TURNING_RIGHT:
      // Left side motors forward, right side motors stop/reverse (spin turn)
      // Left side motors forward
      digitalWrite(LEFT_MOTORS_IN1, HIGH);
      digitalWrite(LEFT_MOTORS_IN2, LOW);
      // Right side motors stop
      digitalWrite(RIGHT_MOTORS_IN3, LOW);
      digitalWrite(RIGHT_MOTORS_IN4, LOW);  // Change to HIGH for sharper turn (reverse right side)
      break;
      
    case STOPPED:
      // All motor pins low
      stopAllMotors();
      break;
  }
}

// ==================== APPLY SPEED TO MOTORS ====================
void applySpeedToMotors() {
  // Set PWM speed on both motor enable pins
  // This controls all 4 motors (2 on each side)
  analogWrite(LEFT_MOTORS_ENA, currentSpeed);
  analogWrite(RIGHT_MOTORS_ENB, currentSpeed);
}

// ==================== STOP ALL MOTORS ====================
void stopAllMotors() {
  // Set all direction pins to LOW (stops all 4 motors)
  digitalWrite(LEFT_MOTORS_IN1, LOW);
  digitalWrite(LEFT_MOTORS_IN2, LOW);
  digitalWrite(RIGHT_MOTORS_IN3, LOW);
  digitalWrite(RIGHT_MOTORS_IN4, LOW);
  
  // Set speed to zero on both sides
  analogWrite(LEFT_MOTORS_ENA, 0);
  analogWrite(RIGHT_MOTORS_ENB, 0);
  
  currentSpeed = 0;
}

// ==================== STATUS DISPLAY ====================
void printStatus() {
  // Display current speed as a progress bar
  Serial.print("Speed: [");
  
  int bars = map(currentSpeed, 0, maxSpeed, 0, 20);
  for (int i = 0; i < 20; i++) {
    if (i < bars) {
      Serial.print("=");
    } else {
      Serial.print("-");
    }
  }
  
  Serial.print("] ");
  Serial.print(currentSpeed);
  Serial.print("/");
  Serial.print(maxSpeed);
  Serial.print(" (");
  Serial.print(map(currentSpeed, 0, maxSpeed, 0, 100));
  Serial.println("%)");
}

/*
 * ==================================================================
 * TROUBLESHOOTING GUIDE:
 * ==================================================================
 * 
 * Problem: Robot doesn't move forward properly
 * Solution: Check motor wiring polarity. If wheels spin in opposite
 *           directions, swap the wire connections for those motors.
 * 
 * Problem: Robot turns when it should go straight
 * Solution: Ensure left side motors are wired together correctly
 *           and right side motors are wired together correctly.
 *           All motors on same side must spin in same direction.
 * 
 * Problem: Weak power or motors don't reach full speed
 * Solution: Check battery voltage (should be 12V), verify all
 *           connections are secure, ensure motors can handle
 *           the current draw when wired in parallel.
 * 
 * Problem: One side stronger than the other
 * Solution: This is normal. You can adjust by modifying the
 *           applySpeedToMotors() function to apply different
 *           speeds to left and right sides (speed compensation).
 * 
 * Problem: Bluetooth not connecting
 * Solution: Verify HC-05 wiring, check pairing code (1234 or 0000),
 *           ensure HC-05 LED is blinking, try re-pairing device.
 * 
 * ==================================================================
 * ADVANCED CUSTOMIZATION:
 * ==================================================================
 * 
 * To add speed compensation (if one side is stronger):
 * Replace applySpeedToMotors() with:
 * 
 * void applySpeedToMotors() {
 *   int leftSpeed = currentSpeed;
 *   int rightSpeed = currentSpeed * 0.95;  // Reduce right side by 5%
 *   analogWrite(LEFT_MOTORS_ENA, leftSpeed);
 *   analogWrite(RIGHT_MOTORS_ENB, rightSpeed);
 * }
 * 
 * To enable sharper turns (spin in place):
 * In setMotorDirection(), change LOW to HIGH on commented lines
 * for TURNING_LEFT and TURNING_RIGHT cases.
 * 
 */
