# FirstBot - Robotics Projects Collection

This repository contains three distinct Arduino-based Bluetooth-controlled robot configurations, each optimized for different behaviors and use cases.

---

## Project Overview

### 1. **Balloon** - Smart Braking 2-Wheel Robot
**Purpose:** Precision control with intelligent stopping mechanism  
**Best for:** Learning robotics, controlled movements, obstacle navigation

**Key Features:**
- Intelligent direction reversal with smart braking
- Smooth multi-phase acceleration and deceleration
- Must fully stop before changing direction (safety feature)
- Prevents sudden motor damage from direction changes
- 2-wheel configuration for tight maneuverability

### 2. **Racing** - Progressive Acceleration 4-Wheel Robot
**Purpose:** High-speed racing with smooth control  
**Best for:** Speed competitions, terrain traversal, outdoor racing

**Key Features:**
- Progressive acceleration while holding buttons
- Gradual deceleration to smooth transitions
- Instant full-speed turning (Left/Right rotation)
- 4-wheel platform for stability
- Real-time speed monitoring via Serial

### 3. **Sumo** - Aggressive Sumo Competition Robot
**Purpose:** Maximum power pushing robot for sumo competitions  
**Best for:** Sumo wrestling battles, aggressive combat scenarios

**Key Features:**
- 100% maximum power output for aggressive pushing
- Zero acceleration delay for instant response
- Rapid direction changes for tactical maneuvering
- Optimized for 154cm diameter (5ft) sumo rings
- No braking delay - instant reversal capability

---

## Hardware Components (Universal)

All three projects use the same core hardware setup with variations:

| Component | Specification |
|-----------|---------------|
| Microcontroller | Arduino Uno |
| Motor Driver | L298N Dual H-Bridge |
| Bluetooth Module | HC-05 |
| Motors | DC Motors (see project specs) |
| Power Supply | 12V Battery (must be fully charged) |
| Programming | Arduino IDE with SoftwareSerial library |

**Motor Configuration:**
- **Balloon & Sumo:** 2 DC Motors (Left + Right wheels)
- **Racing:** 4 DC Motors (Front-Left, Front-Right, Rear-Left, Rear-Right)

---

## Detailed Wiring Setup

### L298N Motor Driver to Arduino Uno

```
L298N Pin     →     Arduino Pin     Description
─────────────────────────────────────────────
IN1           →     7              Left Motors Direction A / Left Motor Direction
IN2           →     6              Left Motors Direction B / Left Motor Direction
IN3           →     5              Right Motors Direction A / Right Motor Direction
IN4           →     4              Right Motors Direction B / Right Motor Direction
ENA           →     9              Left/Left Motors Speed (PWM)
ENB           →     10             Right/Right Motors Speed (PWM)
GND           →     GND            Ground
+5V           →     VIN            Power Input
```

### Motor Outputs

**For Balloon & Sumo (2-wheel):**
- OUT1 & OUT2 → Left Wheel Motor
- OUT3 & OUT4 → Right Wheel Motor

**For Racing (4-wheel):**
- OUT1 & OUT2 → Left Side Motors (Front Left + Rear Left in parallel)
- OUT3 & OUT4 → Right Side Motors (Front Right + Rear Right in parallel)

### HC-05 Bluetooth Module to Arduino

```
HC-05 Pin     →     Arduino Pin     Notes
─────────────────────────────────────────────
VCC           →     5V              Power
GND           →     GND             Ground
TXD           →     Pin 2           Software Serial RX (SoftwareSerial)
RXD           →     Pin 3           Software Serial TX (SoftwareSerial)
```

### Power Distribution

```
12V Battery
├─ (+12V) → L298N +12V input
├─ (GND)  → L298N GND
└─ (GND)  → Arduino GND (Shared ground)

L298N
├─ +5V output → Arduino VIN (Optional, if L298N supports 5V output)
├─ OUT1/OUT2 → Left Motor(s)
└─ OUT3/OUT4 → Right Motor(s)
```

### Important Wiring Notes
- ⚠️ **Remove jumpers** on ENA and ENB pins (on L298N board)
- ⚠️ **Connect removed jumpers** to Arduino pins 9 and 10 for PWM speed control
- ⚠️ **Test motor polarity** - swap motor wires if spin direction is incorrect
- ⚠️ **Ensure 12V battery** can handle current draw of all motors
- ⚠️ **All grounds must be connected** (common ground reference)

---

## Setup Instructions for Each Project

### General Setup (Apply to All)

1. **Install Arduino IDE**
   - Download from https://www.arduino.cc/en/software
   - Install any required drivers for Arduino Uno

2. **Install SoftwareSerial Library**
   - Included by default in Arduino IDE
   - No additional installation needed

3. **Wire all components** according to the wiring diagrams above

4. **Test motor directions individually**
   - Upload code
   - Open Serial Monitor (Tools → Serial Monitor, 9600 baud)
   - Send test commands to verify correct rotation

### Balloon - Smart Braking Configuration

**Optimal Use Case:** Precision control, obstacle avoidance

1. **Motor Testing**
   ```
   Expected behavior:
   - Send 'F' = Forward (or STOP if moving backward)
   - Send 'B' = Backward (or STOP if moving forward)
   - Send 'L' = Turn Left (or STOP if turning right)
   - Send 'R' = Turn Right (or STOP if turning left)
   - Any wheel spinning wrong direction? Swap its wires
   ```

2. **Configuration Options** (Edit balloon.ino)
   ```cpp
   const int maxSpeed = 128;        // 50% = safe speed, 255 = max
   const int torqueBoostSpeed = 90; // Speed to activate boost
   const int accelPhase1Rate = 13;  // Initial acceleration rate
   const int accelPhase2Rate = 8;   // Middle acceleration rate
   const int accelPhase3Rate = 4;   // Final acceleration rate
   const int decelRate = 24;        // Deceleration rate
   const int updateDelay = 3;       // Update frequency (ms)
   ```

3. **Upload and Test**
   - Upload code to Arduino Uno
   - Power on robot (12V battery connected)
   - Open Bluetooth RC Controller app on phone
   - Pair with HC-05 (Default password: 1234 or 0000)
   - Test all commands

### Racing - Progressive Acceleration Configuration

**Optimal Use Case:** Speed competitions, fast traversal

1. **Motor Testing**
   ```
   Expected behavior:
   - Send 'F' or 'f' = Move Forward (accelerates while held)
   - Send 'B' or 'b' = Move Backward (accelerates while held)
   - Send 'L' or 'l' = Turn Left (instant full speed)
   - Send 'R' or 'r' = Turn Right (instant full speed)
   - Send 'S' or 's' = Stop (gradual deceleration)
   ```

2. **Motor Wiring Options**
   - **OPTION 1:** Wire motors in parallel directly to L298N outputs
     - Connect Front Left + Rear Left motors to OUT1 & OUT2 in parallel
     - Connect Front Right + Rear Right motors to OUT3 & OUT4 in parallel
   
   - **OPTION 2:** Use terminal blocks for cleaner connections
     - OUT1 & OUT2 → Terminal Block → Both Left Motors
     - OUT3 & OUT4 → Terminal Block → Both Right Motors

3. **Configuration Options** (Edit racing.ino)
   - Look for speed control constants
   - Adjust acceleration/deceleration rates for your track
   - Modify Serial Monitor output frequency if needed

4. **Critical Notes**
   - Ensure 12V battery can supply current for all 4 motors
   - Wire motors with correct polarity so they spin uniformly
   - Test each motor individually first
   - You can upload code without disconnecting HC-05 (uses pins 2 & 3)

5. **Upload and Test**
   - Upload code to Arduino Uno
   - Power on robot
   - Download "Bluetooth RC Controller" app
   - Pair with HC-05 under Bluetooth settings
   - Use app's 4-button interface for forward/back/left/right
   - Hold Forward/Back buttons to experience smooth acceleration!

### Sumo - Maximum Power Configuration

**Optimal Use Case:** Sumo ring wrestling, aggressive combat

1. **Pre-Competition Checklist**
   - ✅ 12V battery fully charged (critical for power)
   - ✅ Motors secured and balanced
   - ✅ Low center of gravity assembly
   - ✅ Wide, grippy wheels for traction
   - ✅ All motor directions verified

2. **Motor Testing**
   ```
   Expected behavior:
   - Send 'F' = RAM ATTACK (Full speed forward)
   - Send 'B' = RETREAT (Full speed backward)
   - Send 'L' = TURN LEFT (Quick spin)
   - Send 'R' = TURN RIGHT (Quick spin)
   - Send 'S' = STOP (Defensive stance)
   ```

3. **Configuration for Sumo** (Edit sumo.ino)
   ```cpp
   // Sumo uses 100% power output
   const int maxSpeed = 255;  // Full power for maximum push
   // Zero acceleration delay
   // Instant direction reversal enabled
   ```

4. **Sumo Competition Tips**
   - Keep battery fully charged for maximum power
   - Lower center of gravity = harder to push
   - Add weight to increase pushing force
   - Practice quick button combinations
   - Attack from angles, not head-on
   - Use spin moves (rapid L-R-L-R) to find opponent
   - Monitor sumo ring size (154cm/5ft standard)

5. **Advanced Tactics**
   ```
   - Hold F: Continuous pushing attack
   - Tap F rapidly: Ramming attacks
   - F then L/R: Angled attacks
   - B then L/R: Defensive repositioning
   - Rapid L-R-L-R: Spin search pattern
   ```

6. **Upload and Test**
   - Upload code to Arduino Uno
   - Power on robot
   - Pair phone with HC-05
   - Practice button combinations before competition

---

## Bluetooth Commands Reference

### Balloon Commands
| Command | Action | Notes |
|---------|--------|-------|
| F | Forward or STOP if moving back | Smart braking engaged |
| B | Backward or STOP if moving forward | Smart braking engaged |
| L | Turn Left or STOP if turning right | Smooth transition |
| R | Turn Right or STOP if turning left | Smooth transition |
| S | Stop immediately | Instant stop |

### Racing Commands
| Command | Action | Notes |
|---------|--------|-------|
| F or f | Forward (accelerates while held) | Smooth progressive |
| B or b | Backward (accelerates while held) | Smooth progressive |
| L or l | Turn Left (instant full speed) | No acceleration delay |
| R or r | Turn Right (instant full speed) | No acceleration delay |
| S or s | Stop (gradual deceleration) | Smooth stop |

### Sumo Commands
| Command | Action | Notes |
|---------|--------|-------|
| F | RAM ATTACK (100% forward) | Maximum power |
| B | RETREAT (100% backward) | Quick escape |
| L | TURN LEFT (Quick spin) | Instant response |
| R | TURN RIGHT (Quick spin) | Instant response |
| S | STOP | Defensive stance |

---

## Troubleshooting Guide

### Robot Won't Move
- [ ] Check 12V battery voltage (should be ~12V on multimeter)
- [ ] Verify all motor wires are connected securely
- [ ] Test L298N buzzer/indicator lights if equipped
- [ ] Check Arduino is receiving Bluetooth commands (open Serial Monitor)
- [ ] Verify motor polarity (try reversing motor wires temporarily)

### One Motor Doesn't Spin
- [ ] Verify motor wire connection to L298N
- [ ] Check if motor is physically stuck (try spinning by hand)
- [ ] Verify Arduino pin connection (check IN1/IN2 or IN3/IN4)
- [ ] Test with direct 5V connection to motor to verify motor works
- [ ] Replace motor if still not working

### Bluetooth Not Connecting
- [ ] Verify HC-05 power (should have red LED lit)
- [ ] Check HC-05 pins are in correct Serial Monitor
- [ ] Verify Bluetooth password (usually 1234 or 0000)
- [ ] Reset HC-05 and re-pair if needed
- [ ] Ensure Serial pins 2 & 3 are not used by other components

### Uneven Speed (Racing)
- [ ] Verify all 4 motors have similar torque ratings
- [ ] Check motor mounting alignment
- [ ] Verify all wire connections are secure
- [ ] Test individual motor speeds with Serial output
- [ ] Adjust PWM values if motors have different speeds

### Robot Drifts Left/Right
- [ ] Verify motor directions match (test F command)
- [ ] Check wheel alignment and balance
- [ ] Verify motor speeds are equal (use Serial Monitor]
- [ ] Clean motor bearings and wheels
- [ ] Check if ground is shared between drivers

---

## Arduino IDE Setup Quick Reference

```
1. Plug Arduino Uno into computer via USB
2. Tools → Board → Select "Arduino Uno"
3. Tools → Port → Select COM port (Usually COM3, COM4, etc.)
4. File → Open → Select balloon.ino / racing.ino / sumo.ino
5. Sketch → Upload (or press Ctrl+U)
6. Wait for "Upload Complete" message
7. Tools → Serial Monitor to view debug info (9600 baud)
```

---

## Performance Characteristics

| Aspect | Balloon | Racing | Sumo |
|--------|---------|--------|------|
| Max Speed | 50% | 40-100% (progressive) | 100% |
| Acceleration | Smooth 3-phase | Smooth progressive | Instant |
| Turning | Smart braking | Instant full-speed | Instant full-speed |
| Motors | 2-wheel | 4-wheel | 2-wheel |
| Use Case | Precision | Speed racing | Combat |
| Battery | 12V standard | 12V standard | 12V (must be fully charged) |
| Safety | Smart reversal | Smooth transitions | Maximum aggression |

---

## Safety Notes

⚠️ **Always follow these safety guidelines:**
- Never touch moving wheels while powered on
- Ensure workspace is clear before testing
- Keep hands/hair clear of wheels
- Disconnect battery when not in use
- Check for loose wires before powering on
- Keep battery in cool, dry place
- Do not exceed 12V input (will damage components)
- Do not short circuit battery terminals
- Supervise all testing sessions

---

## Additional Resources

- **Arduino Documentation:** https://www.arduino.cc/en/Main/Software
- **L298N Motor Driver Tutorial:** Search Arduino playground
- **HC-05 Bluetooth Setup:** HC-05 default PIN is typically 1234 or 0000
- **Bluetooth RC Controller App:** Available on Google Play Store and Apple App Store

---

## Quick Start Checklist

### Before First Power On
- [ ] All wires connected securely
- [ ] No exposed solder joints touching metal
- [ ] Battery switch is OFF
- [ ] Motor direction verified in code
- [ ] Serial Monitor ready at 9600 baud

### Upload Checklist
- [ ] Arduino board selected (Arduino Uno)
- [ ] Correct COM port selected
- [ ] Code compiled without errors
- [ ] Upload shows "Upload Complete"

### First Test Checklist
- [ ] Motors spin in expected direction
- [ ] All 4 wheels move (for racing model)
- [ ] Bluetooth connection successful
- [ ] Commands received via Serial Monitor
- [ ] Steering balanced left/right

---

## Support & Modifications

For modifications to speed, acceleration, or other parameters:
1. Open the corresponding .ino file
2. Look for configuration constants at the top
3. Modify values carefully
4. Re-upload to Arduino
5. Test and iterate

Each project is self-contained and can be independently modified without affecting others.
