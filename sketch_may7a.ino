#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// Initialize LCD (Address 0x27 or 0x3F are common)
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo humpServo;

// Pin Definitions
const int ir1 = 2;
const int ir2 = 3;
const int trigPin = 5;
const int echoPin = 6;
const int buzzer = 10;
const int servoPin = 9;

// Variables
float distance = 10.0; // Distance between IR sensors in cm
float speedLimit = 2.0; // Limit in km/h
unsigned long t1, t2;
float velocity;

void setup() {
  Serial.begin(9600); // Output for IoT Monitoring
  humpServo.attach(servoPin);
  humpServo.write(0); // Initial position (flat)

  pinMode(ir1, INPUT);
  pinMode(ir2, INPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzer, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.print("Smart Breaker");
  lcd.setCursor(0, 1);
  lcd.print("Ready...");
  delay(2000);
  lcd.clear();
}

void loop() {
  // Speed Calculation
  if (digitalRead(ir1) == LOW) {
    t1 = millis();
    while (digitalRead(ir2) == HIGH); // Wait for vehicle to trigger 2nd sensor
    t2 = millis();

    float timeTaken = (t2 - t1) / 1000.0; // Convert to seconds
    velocity = (distance / 100.0) / timeTaken * 3.6; // Convert to km/h

    lcd.clear();
    lcd.print("Speed: ");
    lcd.print(velocity);
    lcd.print("km/h");

    if (velocity > speedLimit) {
      lcd.setCursor(0, 1);
      lcd.print("VIOLATION!");
      digitalWrite(buzzer, HIGH);
      humpServo.write(90); // Raise breaker

      // IoT/Serial Log
      Serial.print("Violation Recorded: ");
      Serial.print(velocity);
      Serial.println(" km/h");

      // SAFETY: Wait until car clears (Ultrasonic Distance > 20cm)
      delay(1000); 
      while (getDistance() < 20) {
        lcd.setCursor(0, 1);
        lcd.print("Car on Hump... ");
      }
      
      humpServo.write(0); // Lower safely
      digitalWrite(buzzer, LOW);
      lcd.clear();
      lcd.print("Scanning...");
    }
  }
}

long getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH);
  return duration * 0.034 / 2;
}