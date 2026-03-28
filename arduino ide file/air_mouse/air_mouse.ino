#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <BleMouse.h>

#define LEFT_BUTTON  32   
#define RIGHT_BUTTON 13   

// --- ULTRA SMOOTH TUNING ---
float sensitivity = 5.0;   // WAS 12.0. Lower = Slower/More precise.
float deadzone = 2.5;      // WAS 0.8. Higher = Less accidental movement.
float smoothing = 0.05;    // WAS 0.2. Closer to 0.01 = Maximum smoothness/Higher lag.

float filteredX = 0, filteredY = 0;

Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);
BleMouse bleMouse("ESP32 Air Mouse", "Aarush", 100);

void setup() {
  Serial.begin(115200);
  
  pinMode(LEFT_BUTTON, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);

  if(!accel.begin()) {
    Serial.println("Sensor Error!");
    while(1);
  }

  accel.setRange(ADXL345_RANGE_2_G);
  bleMouse.begin();
}

void loop() {
  if(bleMouse.isConnected()) {
    sensors_event_t event;
    accel.getEvent(&event);

    // Exponential Moving Average (EMA) Filter
    // formula: filtered = (current * alpha) + (previous * (1 - alpha))
    filteredX = (event.acceleration.y * smoothing) + (filteredX * (1.0 - smoothing));
    filteredY = (event.acceleration.x * smoothing) + (filteredY * (1.0 - smoothing));

    int moveX = 0;
    int moveY = 0;

    // Apply the tighter Deadzone
    if (abs(filteredX) > deadzone) {
        // Subtract deadzone from value so movement starts from 0, not a "jump"
        float speedX = (filteredX > 0) ? (filteredX - deadzone) : (filteredX + deadzone);
        moveX = (int)(-speedX * sensitivity);
    }
    
    if (abs(filteredY) > deadzone) {
        float speedY = (filteredY > 0) ? (filteredY - deadzone) : (filteredY + deadzone);
        moveY = (int)(-speedY * sensitivity);
    }

    // Move Mouse
    if (moveX != 0 || moveY != 0) {
      bleMouse.move(moveX, moveY);
    }

    // Buttons
    if (digitalRead(LEFT_BUTTON) == LOW) bleMouse.press(MOUSE_LEFT);
    else bleMouse.release(MOUSE_LEFT);

    if (digitalRead(RIGHT_BUTTON) == LOW) bleMouse.press(MOUSE_RIGHT);
    else bleMouse.release(MOUSE_RIGHT);
  }
  
  delay(10); // 100Hz update rate for fluid motion
}