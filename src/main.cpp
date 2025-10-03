#include <Arduino.h>

// RAMPS 1.4 Stepper Motor Pin Definitions
// X Motor (X-axis)
#define X_STEP_PIN 54
#define X_DIR_PIN 55
#define X_ENABLE_PIN 38

// Y Motor (Y-axis)
#define Y_STEP_PIN 60
#define Y_DIR_PIN 61
#define Y_ENABLE_PIN 56

// Z Motor (Z-axis)
#define Z_STEP_PIN 46
#define Z_DIR_PIN 48
#define Z_ENABLE_PIN 62

// E0 Motor (Extruder 0)
#define E0_STEP_PIN 26
#define E0_DIR_PIN 28
#define E0_ENABLE_PIN 24

// E1 Motor (Extruder 1)
#define E1_STEP_PIN 36
#define E1_DIR_PIN 34
#define E1_ENABLE_PIN 30

// Motor configuration
#define STEPS_PER_REV 200    // Typical stepper motor steps per revolution (1.8° per step)

// Motor structure to hold motor information
struct Motor {
  int stepPin;
  int dirPin;
  int enablePin;
  bool isActive;
  unsigned long stepDelay;
  unsigned long lastStepTime;
  bool stepState;
};

// Create array of motors
Motor motors[5] = {
  {X_STEP_PIN, X_DIR_PIN, X_ENABLE_PIN, false, 0, 0, false},   // Motor 0 (X)
  {Y_STEP_PIN, Y_DIR_PIN, Y_ENABLE_PIN, false, 0, 0, false},   // Motor 1 (Y)
  {Z_STEP_PIN, Z_DIR_PIN, Z_ENABLE_PIN, false, 0, 0, false},   // Motor 2 (Z)
  {E0_STEP_PIN, E0_DIR_PIN, E0_ENABLE_PIN, false, 0, 0, false}, // Motor 3 (E0)
  {E1_STEP_PIN, E1_DIR_PIN, E1_ENABLE_PIN, false, 0, 0, false}  // Motor 4 (E1)
};

// Serial command buffer
String commandBuffer = "";

// Function declarations
void setupMotor(int stepPin, int dirPin, int enablePin);
void processSerialCommand(String command);
void parseNoteCommand(String command);
void playNote(int channel, int note, float duration);
void stopNote(int channel, int note);
float noteToFrequency(int note);
void updateMotors();

void setup() {
  // Initialize serial communication
  Serial.begin(115200);
  Serial.println("🎵 RAMPS 1.4 - MIDI Stepper Motor Controller 🎵");
  Serial.println("==============================================");
  
  // Setup all motors
  for (int i = 0; i < 5; i++) {
    setupMotor(motors[i].stepPin, motors[i].dirPin, motors[i].enablePin);
  }
  
  Serial.println("✅ All motors initialized and ready!");
  Serial.println("");
  Serial.println("🎹 Channel to Motor Mapping (using channel % 5):");
  Serial.println("   Any Channel 0, 5, 10, 15... -> Motor 0 (X-axis)");
  Serial.println("   Any Channel 1, 6, 11, 16... -> Motor 1 (Y-axis)");
  Serial.println("   Any Channel 2, 7, 12, 17... -> Motor 2 (Z-axis)");
  Serial.println("   Any Channel 3, 8, 13, 18... -> Motor 3 (E0)");
  Serial.println("   Any Channel 4, 9, 14, 19... -> Motor 4 (E1)");
  Serial.println("");
  Serial.println("🎼 Command format: C{channel}:N{note}:D{duration} or C{channel}:OFF:N{note}");
  Serial.println("📡 Waiting for MIDI commands...");
  Serial.println("==============================================");
}

void loop() {
  // Check for incoming serial commands
  while (Serial.available() > 0) {
    char incomingByte = Serial.read();
    
    if (incomingByte == '\n') {
      // Process complete command
      if (commandBuffer.length() > 0) {
        processSerialCommand(commandBuffer);
        commandBuffer = "";
      }
    } else {
      // Add character to buffer
      commandBuffer += incomingByte;
    }
  }
  
  // Update all active motors
  updateMotors();
}

void setupMotor(int stepPin, int dirPin, int enablePin) {
  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
  pinMode(enablePin, OUTPUT);
  
  // Enable the motor (LOW = enabled on RAMPS 1.4)
  digitalWrite(enablePin, LOW);
  
  // Set initial direction
  digitalWrite(dirPin, LOW);
}

void stepMotor(int stepPin, int dirPin, int steps, bool direction) {
  // Set direction (true = clockwise, false = counterclockwise)
  digitalWrite(dirPin, direction ? HIGH : LOW);
  
  // Generate step pulses (using 2000 microsecond default delay)
  for (int i = 0; i < steps; i++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(2000);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(2000);
  }
}

void rotateMotor(int motorIndex, int rotations, bool direction) {
  int stepPin, dirPin;
  String motorName;
  
  // Select motor pins based on index
  switch (motorIndex) {
    case 0: // X Motor
      stepPin = X_STEP_PIN;
      dirPin = X_DIR_PIN;
      motorName = "X";
      break;
    case 1: // Y Motor
      stepPin = Y_STEP_PIN;
      dirPin = Y_DIR_PIN;
      motorName = "Y";
      break;
    case 2: // Z Motor
      stepPin = Z_STEP_PIN;
      dirPin = Z_DIR_PIN;
      motorName = "Z";
      break;
    case 3: // E0 Motor
      stepPin = E0_STEP_PIN;
      dirPin = E0_DIR_PIN;
      motorName = "E0";
      break;
    case 4: // E1 Motor
      stepPin = E1_STEP_PIN;
      dirPin = E1_DIR_PIN;
      motorName = "E1";
      break;
    default:
      Serial.println("Invalid motor index!");
      return;
  }
  
  int totalSteps = STEPS_PER_REV * rotations;
  String directionStr = direction ? "CW" : "CCW";
  
  Serial.print("Rotating ");
  Serial.print(motorName);
  Serial.print(" motor ");
  Serial.print(rotations);
  Serial.print(" rotation(s) ");
  Serial.println(directionStr);
  
  stepMotor(stepPin, dirPin, totalSteps, direction);
}

void testAllMotors() {
  Serial.println("\n=== Starting Motor Test Sequence ===");
    
  // Test each motor individually
  for (int motor = 0; motor < 5; motor++) {
    // Rotate 1 full rotation clockwise
    rotateMotor(motor, 1, true);
    delay(1000);
    
    // Rotate 1 full rotation counterclockwise
    rotateMotor(motor, 1, false);
    delay(1000);
  }
  
  Serial.println("=== Individual Motor Tests Complete ===");
  
  // Test all motors simultaneously (half rotation each direction)
  Serial.println("\n=== Testing All Motors Simultaneously ===");
  
  // Set all motors to clockwise direction
  digitalWrite(X_DIR_PIN, HIGH);
  digitalWrite(Y_DIR_PIN, HIGH);
  digitalWrite(Z_DIR_PIN, HIGH);
  digitalWrite(E0_DIR_PIN, HIGH);
  digitalWrite(E1_DIR_PIN, HIGH);
  
  Serial.println("All motors rotating CW simultaneously...");
  
  // Step all motors together for half rotation
  for (int i = 0; i < STEPS_PER_REV / 2; i++) {
    // Step all motors at the same time
    digitalWrite(X_STEP_PIN, HIGH);
    digitalWrite(Y_STEP_PIN, HIGH);
    digitalWrite(Z_STEP_PIN, HIGH);
    digitalWrite(E0_STEP_PIN, HIGH);
    digitalWrite(E1_STEP_PIN, HIGH);
    
    delayMicroseconds(2000);
    
    digitalWrite(X_STEP_PIN, LOW);
    digitalWrite(Y_STEP_PIN, LOW);
    digitalWrite(Z_STEP_PIN, LOW);
    digitalWrite(E0_STEP_PIN, LOW);
    digitalWrite(E1_STEP_PIN, LOW);
    
    delayMicroseconds(2000);
  }
  
  delay(1000);
  
  // Set all motors to counterclockwise direction
  digitalWrite(X_DIR_PIN, LOW);
  digitalWrite(Y_DIR_PIN, LOW);
  digitalWrite(Z_DIR_PIN, LOW);
  digitalWrite(E0_DIR_PIN, LOW);
  digitalWrite(E1_DIR_PIN, LOW);
  
  Serial.println("All motors rotating CCW simultaneously...");
  
  // Step all motors together for half rotation in opposite direction
  for (int i = 0; i < STEPS_PER_REV / 2; i++) {
    // Step all motors at the same time
    digitalWrite(X_STEP_PIN, HIGH);
    digitalWrite(Y_STEP_PIN, HIGH);
    digitalWrite(Z_STEP_PIN, HIGH);
    digitalWrite(E0_STEP_PIN, HIGH);
    digitalWrite(E1_STEP_PIN, HIGH);
    
    delayMicroseconds(2000);
    
    digitalWrite(X_STEP_PIN, LOW);
    digitalWrite(Y_STEP_PIN, LOW);
    digitalWrite(Z_STEP_PIN, LOW);
    digitalWrite(E0_STEP_PIN, LOW);
    digitalWrite(E1_STEP_PIN, LOW);
    
    delayMicroseconds(2000);
  }
  
  Serial.println("=== Simultaneous Motor Test Complete ===");
}

// Process incoming serial commands from Python
void processSerialCommand(String command) {
  Serial.print("Received: ");
  Serial.println(command);
  
  // Parse command format: C{channel}:N{note}:D{duration} or C{channel}:OFF:N{note}
  if (command.startsWith("C") && command.indexOf(":") > 0) {
    parseNoteCommand(command);
  } else {
    Serial.println("Invalid command format");
  }
}

// Parse note commands and control motors
void parseNoteCommand(String command) {
  int channelIndex = command.indexOf("C") + 1;
  int firstColon = command.indexOf(":");
  int secondColon = command.indexOf(":", firstColon + 1);
  int thirdColon = command.indexOf(":", secondColon + 1);
  
  if (firstColon == -1) return;
  
  // Extract channel number
  int originalChannel = command.substring(channelIndex, firstColon).toInt();
  int mappedMotor = originalChannel % 5;  // Map any channel to motors 0-4
  
  // Check if it's a note OFF command
  if (command.indexOf("OFF") > 0) {
    // Format: C{channel}:OFF:N{note}
    int noteIndex = command.indexOf("N") + 1;
    int note = command.substring(noteIndex).toInt();
    
    Serial.print("Note OFF - Original Channel: ");
    Serial.print(originalChannel);
    Serial.print(" -> Motor: ");
    Serial.print(mappedMotor);
    Serial.print(", Note: ");
    Serial.print(note);
    Serial.print(" (");
    Serial.print(noteToFrequency(note), 2);
    Serial.println(" Hz)");
    
    stopNote(mappedMotor, note);
  } else {
    // Format: C{channel}:N{note}:D{duration}
    int noteIndex = command.indexOf("N") + 1;
    int durationIndex = command.indexOf("D") + 1;
    
    if (secondColon == -1 || durationIndex == 0) return;
    
    int note = command.substring(noteIndex, secondColon).toInt();
    float duration = command.substring(durationIndex).toFloat();
    float frequency = noteToFrequency(note);
    
    Serial.print("Note ON - Original Channel: ");
    Serial.print(originalChannel);
    Serial.print(" -> Motor: ");
    Serial.print(mappedMotor);
    Serial.print(", Note: ");
    Serial.print(note);
    Serial.print(" (");
    Serial.print(frequency, 2);
    Serial.print(" Hz), Duration: ");
    Serial.print(duration);
    Serial.println("s");
    
    playNote(mappedMotor, note, duration);
  }
}

// Start playing a note on specified channel
void playNote(int motorIndex, int note, float duration) {
  if (motorIndex < 0 || motorIndex >= 5) {
    Serial.print("❌ Invalid motor index: ");
    Serial.println(motorIndex);
    return;
  }
  
  // Convert MIDI note to frequency
  float frequency = noteToFrequency(note);
  
  // Calculate step delay for this frequency
  unsigned long stepDelay = (unsigned long)(1000000.0 / (frequency * 2));
  
  // Configure motor
  motors[motorIndex].isActive = true;
  motors[motorIndex].stepDelay = stepDelay;
  motors[motorIndex].lastStepTime = micros();
  motors[motorIndex].stepState = false;
  
  // Set direction (clockwise for now)
  digitalWrite(motors[motorIndex].dirPin, HIGH);
  
  String motorNames[] = {"X", "Y", "Z", "E0", "E1"};
  Serial.print("✅ Motor ");
  Serial.print(motorIndex);
  Serial.print(" (");
  Serial.print(motorNames[motorIndex]);
  Serial.print(") playing at ");
  Serial.print(frequency, 2);
  Serial.print(" Hz, delay: ");
  Serial.print(stepDelay);
  Serial.println(" μs");
}

// Stop playing a note on specified channel
void stopNote(int motorIndex, int note) {
  if (motorIndex < 0 || motorIndex >= 5) {
    Serial.print("❌ Invalid motor index: ");
    Serial.println(motorIndex);
    return;
  }
  
  // Stop motor
  motors[motorIndex].isActive = false;
  digitalWrite(motors[motorIndex].stepPin, LOW);
  
  String motorNames[] = {"X", "Y", "Z", "E0", "E1"};
  Serial.print("🛑 Motor ");
  Serial.print(motorIndex);
  Serial.print(" (");
  Serial.print(motorNames[motorIndex]);
  Serial.print(") stopped");
}

// Convert MIDI note number to frequency in Hz
float noteToFrequency(int note) {
  // MIDI note 69 = A4 = 440 Hz
  // Formula: f = 440 * 2^((note - 69) / 12)
  return 440.0 * pow(2.0, (note - 69) / 12.0);
}

// Update all active motors
void updateMotors() {
  unsigned long currentTime = micros();
  
  for (int i = 0; i < 5; i++) {
    if (motors[i].isActive && currentTime - motors[i].lastStepTime >= motors[i].stepDelay) {
      motors[i].stepState = !motors[i].stepState;
      digitalWrite(motors[i].stepPin, motors[i].stepState ? HIGH : LOW);
      motors[i].lastStepTime = currentTime;
    }
  }
}