// Set to 1 for Wokwi Serial Monitor output, 0 for physical BLE hardware.
#define CEDD_SIMULATION 0

#if !CEDD_SIMULATION
#include <BleMouse.h>
#endif
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

#if !CEDD_SIMULATION
BleMouse bleMouse("ESP32 BLE Mouse");
#endif
Adafruit_MPU6050 mpu;

// Button pins
#define LEFT_CLICK_PIN  18
#define RIGHT_CLICK_PIN 19
#define SCROLL_UP_PIN   14
#define SCROLL_DOWN_PIN 27

// Base sensitivity and threshold
float baseSensitivity = 10.0;  // Adjust for overall speed
float threshold       = 0.01;   // Deadzone to avoid jitter

void setup() {
  Serial.begin(115200);
  Serial.println("Starting BLE Mouse with MPU6050 (Simple Version)");

  // Start BLE
#if !CEDD_SIMULATION
  bleMouse.begin();
#endif

  // Start MPU
  Wire.begin(21, 22);
  if (!mpu.begin()) {
    Serial.println("MPU6050 not found, check wiring!");
    while (1) delay(10);
  }

  // Configure MPU ranges
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // Buttons as input with pullups
  pinMode(LEFT_CLICK_PIN, INPUT_PULLUP);
  pinMode(RIGHT_CLICK_PIN, INPUT_PULLUP);
  pinMode(SCROLL_UP_PIN, INPUT_PULLUP);
  pinMode(SCROLL_DOWN_PIN, INPUT_PULLUP);

#if CEDD_SIMULATION
  Serial.println("SIMULATION ready: adjust MPU6050 rotation Y/Z and press buttons.");
#else
  Serial.println("Setup complete, waiting for BLE connection...");
#endif
}

void loop() {
#if CEDD_SIMULATION
  {
#else
  if (bleMouse.isConnected()) {
#endif
    // --- MPU6050 Gyro Movement ---
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    // Raw gyro values directly
    float gyroY = g.gyro.y; // Pitch
    float gyroZ = g.gyro.z; // Yaw

    // Map gyro movement to cursor
    float moveX = gyroZ; // horizontal
    float moveY = gyroY; // vertical

    // Deadzone filter
    if (fabs(moveX) < threshold) moveX = 0;
    if (fabs(moveY) < threshold) moveY = 0;

    // Dynamic sensitivity scaling
    float speed = sqrt(moveX * moveX + moveY * moveY);
    float dynamicSensitivity = baseSensitivity * (1 + speed * 0.2);

    // Apply scaling
    moveX *= dynamicSensitivity;
    moveY *= dynamicSensitivity+2;

    // Send cursor movement
    if ((int)moveX != 0 || (int)moveY != 0) {
#if CEDD_SIMULATION
      static unsigned long lastReport = 0;
      if (millis() - lastReport >= 100) {
        Serial.print("MOVE x=");
        Serial.print((int)-moveX);
        Serial.print(" y=");
        Serial.println((int)moveY);
        lastReport = millis();
      }
#else
      // BLE relative movement is a signed 8-bit value. Clamp fast rotations.
      int reportX = constrain((int)-moveX, -127, 127);
      int reportY = constrain((int)moveY, -127, 127);
      bleMouse.move(reportX, reportY); // invert X for natural feel
#endif
    }

    // --- Button Actions ---
#if CEDD_SIMULATION
    // Report click transitions rather than flooding Serial on every loop.
    static bool leftPressed = false;
    static bool rightPressed = false;
    bool leftNow = digitalRead(LEFT_CLICK_PIN) == LOW;
    bool rightNow = digitalRead(RIGHT_CLICK_PIN) == LOW;
    if (leftNow != leftPressed) {
      Serial.println(leftNow ? "LEFT pressed" : "LEFT released");
      leftPressed = leftNow;
    }
    if (rightNow != rightPressed) {
      Serial.println(rightNow ? "RIGHT pressed" : "RIGHT released");
      rightPressed = rightNow;
    }
#else
    if (digitalRead(LEFT_CLICK_PIN) == LOW) {
      bleMouse.press(MOUSE_LEFT);
    } else {
      bleMouse.release(MOUSE_LEFT);
    }

    if (digitalRead(RIGHT_CLICK_PIN) == LOW) {
      bleMouse.press(MOUSE_RIGHT);
    } else {
      bleMouse.release(MOUSE_RIGHT);
    }

#endif

    if (digitalRead(SCROLL_UP_PIN) == LOW) {
#if CEDD_SIMULATION
      Serial.println("SCROLL up");
#else
      bleMouse.move(0, 0, 1); // scroll up
#endif
      delay(150);
    }

    if (digitalRead(SCROLL_DOWN_PIN) == LOW) {
#if CEDD_SIMULATION
      Serial.println("SCROLL down");
#else
      bleMouse.move(0, 0, -1); // scroll down
#endif
      delay(150);
    }
  }

  delay(5); // small delay for smoother control
}
