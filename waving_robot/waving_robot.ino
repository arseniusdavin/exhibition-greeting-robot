#include <Servo.h> // Include the servo library

// --- Define Pin Connections ---
const int LEFT_IR_PIN = 4;
const int RIGHT_IR_PIN = 3;
const int SERVO_PIN = 9;

// --- Define Angles ---
const int LEFT_ANGLE = 170;
const int RIGHT_ANGLE = 70;

// --- NEW: Define Time Constants (in milliseconds) ---
const long HAND_GRACE_PERIOD = 1000; // 1 second to wait for hand to move
const long GREETING_TIMEOUT = 15000; // 15 seconds max for one greeting session
const long COOLDOWN_PERIOD = 3000;  // 3 second break after greeting

// Create a servo object
Servo myServo;

// --- NEW: State Machine ---
// We will use an 'enum' to define the robot's possible states
enum State {
  IDLE,      // Waving randomly
  GREETING,  // Actively responding to a hand
  COOLDOWN   // Paused after a greeting
};
State currentState = IDLE; // Start in IDLE mode

// --- Timers (using unsigned long for millis()) ---
unsigned long lastIdleMoveTime = 0; // For idle waving
unsigned long lastHandSeenTime = 0; // For the 1s grace period
unsigned long greetingStartTime = 0; // For the 15s greeting timeout
unsigned long cooldownStartTime = 0; // For the 3s cooldown

// --- Idle Mode Variables (from Step 2) ---
long randomIdleDelay = 1000;
int idlePositionState = 0; // 0 = at right, 1 = at left

void setup() {
  Serial.begin(9600);
  Serial.println("Waving Robot - Step 3 Initialized");

  myServo.attach(SERVO_PIN);
  
  pinMode(LEFT_IR_PIN, INPUT);
  pinMode(RIGHT_IR_PIN, INPUT);
  
  // Seed the random number generator
  randomSeed(analogRead(A0)); // Leave A0 unconnected
  
  // Set initial position and state
  myServo.write(RIGHT_ANGLE);
  idlePositionState = 0;
  lastIdleMoveTime = millis();
  randomIdleDelay = random(500, 2001);
}

void loop() {
  // Get the current time once at the start of the loop
  unsigned long currentTime = millis();

  // Read sensor states at the start of every loop
  int leftState = digitalRead(LEFT_IR_PIN);
  int rightState = digitalRead(RIGHT_IR_PIN);

  //dont remove the debug code here
  Serial.print("Left: ");
  Serial.print(leftState);
  Serial.print(" || Right: ");
  Serial.println(rightState);

  // --- This is the State Machine ---
  switch (currentState) {

    // --- CASE 1: IDLE STATE ---
    case IDLE:
      // Check if a hand is detected
      if (leftState == LOW || rightState == LOW) {
        // --- Hand Detected! Switch to GREETING state ---
        currentState = GREETING;
        greetingStartTime = currentTime; // Log when the greeting started (for 15s timeout)
        lastHandSeenTime = currentTime;  // Log when the hand was first seen (for 1s grace)
        
        Serial.println("Hand detected! -> Entering GREETING mode.");
        
        // Move the servo immediately to the detected side
        if (leftState == LOW) {
          myServo.write(LEFT_ANGLE);
        } else {
          myServo.write(RIGHT_ANGLE);
        }
      } 
      else {
        // --- No hand detected, continue idle waving ---
        if (currentTime - lastIdleMoveTime > randomIdleDelay) {
          lastIdleMoveTime = currentTime; // Reset the idle timer
          randomIdleDelay = random(1500, 4001); // Get a new random delay

          if (idlePositionState == 0) {
            myServo.write(LEFT_ANGLE);
            Serial.print("Idle wave: Left (wait ");
            idlePositionState = 1;
          } else {
            myServo.write(RIGHT_ANGLE);
            Serial.print("Idle wave: Right (wait ");
            idlePositionState = 0;
          }
          Serial.print(randomIdleDelay);
          Serial.println(" ms)");
        }
      }
      break; // End of IDLE state

    // --- CASE 2: GREETING STATE ---
    case GREETING:
      // Check for 15-second total timeout
      if (currentTime - greetingStartTime > GREETING_TIMEOUT) {
        Serial.println("Greeting timed out (15s) -> Entering COOLDOWN.");
        currentState = COOLDOWN;
        cooldownStartTime = currentTime;
        break; // Exit GREETING state
      }

      // Check if a hand is *currently* visible
      if (leftState == LOW) {
        myServo.write(LEFT_ANGLE);
        lastHandSeenTime = currentTime; // Reset the 1-second grace timer
      } 
      else if (rightState == LOW) {
        myServo.write(RIGHT_ANGLE);
        lastHandSeenTime = currentTime; // Reset the 1-second grace timer
      } 
      else {
        // --- No hand visible. Check if the 1-second grace period is over ---
        if (currentTime - lastHandSeenTime > HAND_GRACE_PERIOD) {
          // Grace period is over, hand is officially gone.
          Serial.println("Hand lost for 1s. -> Entering COOLDOWN.");
          currentState = COOLDOWN;
          cooldownStartTime = currentTime;
        }
        // If grace period is *not* over, do nothing.
        // Just hold the current position and wait.
      }
      break; // End of GREETING state

    // --- CASE 3: COOLDOWN STATE ---
    case COOLDOWN:
      // Do nothing but wait for the 3-second timer to finish
      if (currentTime - cooldownStartTime > COOLDOWN_PERIOD) {
        Serial.println("Cooldown (3s) over. -> Entering IDLE mode.");
        currentState = IDLE;
        
        // Reset the idle timer to start a new wave immediately
        lastIdleMoveTime = currentTime;
        randomIdleDelay = random(500, 2001);
        
        // Set the idle state based on the servo's last position
        if (myServo.read() > 120) { // If it's on the left
          idlePositionState = 1;
        } else { // If it's on the right
          idlePositionState = 0;
        }
      }
      break; // End of COOLDOWN state
  }
}