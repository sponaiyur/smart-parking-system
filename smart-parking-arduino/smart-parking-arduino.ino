#include <Servo.h>

// Pin definitions
const int IRPin = 9;      // Entry IR sensor pin
const int servoPin = 6;     // Servo motor pin

// Ultrasonic sensor pins for each parking slot
const int trigPin1 = 2, echoPin1 = 3;    // Slot 1 ultrasonic sensors
const int trigPin2 = 4, echoPin2 = 5;    // Slot 2 ultrasonic sensors  


// Traffic LED module pins (3 LEDs per slot)
const int greenLED1 = 10, yellowLED1 = 7, redLED1 = 8;  // Slot 1 LEDs
const int greenLED2 = 11, yellowLED2 = 12, redLED2 = 13;    // Slot 2 LEDs

// Create objects
Servo barrierServo;

// Variables
const int barrierDelay = 2000;    // Time to keep barrier open (2 seconds)

bool barrierOpen = false;
unsigned long barrierOpenTime = 0;

// Distance thresholds (in cm)
const int greenThreshold = 20;   // >20cm = vacant (green)
const int yellowThreshold = 9;  // 20-9cm = approaching (yellow)
                               // <9cm = parked (red)

// Parking slots status
int slot1Distance = 0;
int slot2Distance = 0;

String slot1;
String slot2;

int totalSlots = 2;
int occupiedSlots = 0;
int vacantSlots = 2;

void setup() {
  // Initialize pins
  pinMode(IRPin, INPUT);  // IR sensor for entry
  
  // Ultrasonic sensor pins for parking slots
  pinMode(trigPin1, OUTPUT);
  pinMode(echoPin1, INPUT);
  pinMode(trigPin2, OUTPUT);
  pinMode(echoPin2, INPUT);
  
  // Traffic LED module pins
  pinMode(greenLED1, OUTPUT);
  pinMode(yellowLED1, OUTPUT);
  pinMode(redLED1, OUTPUT);
  pinMode(greenLED2, OUTPUT);
  pinMode(yellowLED2, OUTPUT);
  pinMode(redLED2, OUTPUT);

  // Attach servo
  barrierServo.attach(servoPin);

  // Initialize serial communication
  Serial.begin(9600);
  
  // Set initial barrier position (closed)
  barrierServo.write(0);  // 0 degrees = barrier down/closed

  updateLEDs();
  
  Serial.println("Smart Parking System Initialized");
  Serial.println("Using IR for entry, Ultrasonic for slots");
  Serial.println("Green: >9cm, Yellow: 2-9cm, Red: <2cm");
}


void loop() {
  // Check parking slot distances
  checkParkingSlots();
  
  // Update LEDs
  updateLEDs();
  
  // Check IR sensor for incoming vehicles
  bool carDetected = !digitalRead(IRPin); // IR sensor: LOW = object detected
  
  // Print status for debugging
  
    Serial.print("{");
    Serial.print("\"slot1Distance\":");
    Serial.print(slot1Distance);
    Serial.print(",\"slot1\":\"");
    Serial.print(slot1);
    Serial.print("\",\"slot2Distance\":");
    Serial.print(slot2Distance);
    Serial.print(",\"slot2\":\"");
    Serial.print(slot2);
    Serial.print("\",\"vacant\":");
    Serial.print(vacantSlots);
    Serial.print(",\"objectDetected\":");
    Serial.print(!digitalRead(IRPin) ? 1 : 0);
    Serial.println("}");
  
  // Check if vehicle detected and parking available
  if (carDetected) {
    if (!barrierOpen && vacantSlots > 0) {
      openBarrier();
    } else if (!barrierOpen && vacantSlots == 0) {
      displayFullMessage();
    }
    // Reset timer if vehicle still detected
    if (barrierOpen) {
      barrierOpenTime = millis();
    }
  }
  
  // Check if barrier should be closed
  if (barrierOpen && (millis() - barrierOpenTime >= barrierDelay)) {
    closeBarrier();
  }
  
  delay(200); // Delay for stability
}

void openBarrier() {
  Serial.println("Vehicle detected! Parking available - Opening barrier...");
  barrierServo.write(90);  // 90 degrees = barrier up/open
  barrierOpen = true;
  barrierOpenTime = millis();
}

void closeBarrier() {
  Serial.println("Closing barrier...");
  barrierServo.write(0);   // 0 degrees = barrier down/closed
  barrierOpen = false;
  Serial.println("Barrier closed");
}

void displayFullMessage() {
  static unsigned long lastFullMessage = 0;
  
  // Show "FULL" message every 2 seconds to avoid spam
  if (millis() - lastFullMessage > 2000) {
    Serial.println("Parking Full - Access Denied");
    delay(1500);
    lastFullMessage = millis();
  }
}

void checkParkingSlots() {
  // Read ultrasonic sensors for each slot
  slot1Distance = measureDistance(trigPin1, echoPin1);
  delay(70); // allow echo to die out
  slot2Distance = measureDistance(trigPin2, echoPin2);
  delay(70);

  // Sensor recovery if faulty
  if (slot1Distance == -1) slot1Distance = 100;  // Assume vacant
  if (slot2Distance == -1) slot2Distance = 100;

  occupiedSlots = 0;
  if (slot1Distance <= yellowThreshold) occupiedSlots++;
  if (slot2Distance <= yellowThreshold) occupiedSlots++;

  vacantSlots = totalSlots - occupiedSlots;
}

int measureDistance(int trigPin, int echoPin) {
  // Clear the trigger pin
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  
  // Send 10 microsecond pulse
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // Read echo pin and calculate distance
  long duration = pulseIn(echoPin, HIGH,30000);
  if (duration == 0) {
    return -1; // No echo received
  }

  int distance = duration * 0.034 / 2; // Convert to cm
  static int lastValidDistance;
  
  // Return valid distance (filter out erroneous readings)
  if (distance > 0 && distance < 400) {
    lastValidDistance=distance;
    return distance;
  } else {
    return lastValidDistance; // Default to "vacant" if sensor error
  }
}

void updateLEDs() {
  // Slot 1 LEDs - based on distance
  slot1=updateSlotLEDs(slot1Distance, greenLED1, yellowLED1, redLED1);
  
  // Slot 2 LEDs - based on distance
  slot2=updateSlotLEDs(slot2Distance, greenLED2, yellowLED2, redLED2); 
}



String updateSlotLEDs(int distance, int greenPin, int yellowPin, int redPin) {
  if (distance > greenThreshold) {
    // Vacant - Green LED
    digitalWrite(greenPin, HIGH);
    digitalWrite(yellowPin, LOW);
    digitalWrite(redPin, LOW);
    return "green";

  } else if (distance > yellowThreshold) {
    // Car approaching/parking - Yellow LED
    digitalWrite(greenPin, LOW);
    digitalWrite(yellowPin, HIGH);
    digitalWrite(redPin, LOW);
    return "yellow";

  } else {
    // Car parked - Red LED
    digitalWrite(greenPin, LOW);
    digitalWrite(yellowPin, LOW);
    digitalWrite(redPin, HIGH);
    return "red";
  }
}

