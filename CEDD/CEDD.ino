// 1 for Wokwi, 0 for Bluetooth hardware.
#ifndef CEDD_SIMULATION
#define CEDD_SIMULATION 0
#endif
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <math.h>
#if !CEDD_SIMULATION
#include <BleMouse.h>
BleMouse bleMouse("ESP32 BLE Mouse");
#endif

// Gyro readings and deadzone are in radians/second.
constexpr int SDA_PIN = 21, SCL_PIN = 22;
constexpr int LEFT_PIN = 18, RIGHT_PIN = 19, UP_PIN = 14, DOWN_PIN = 27;
// Conservative starting speed for the first physical test.
constexpr float SENSITIVITY = 5.0f, DEADZONE = 0.03f;
constexpr bool SWAP_AXES = false;
constexpr int X_DIRECTION = -1, Y_DIRECTION = 1;
constexpr unsigned long SAMPLE_MS = 5, DEBOUNCE_MS = 25, SCROLL_MS = 150;
constexpr unsigned long SENSOR_SETTLE_MS = 1000;
constexpr int CALIBRATION_SAMPLES = 400;
constexpr unsigned long CALIBRATION_SAMPLE_MS = 5;
constexpr uint8_t MPU_ADDRESS = 0x68; // AD0 low
static_assert(SAMPLE_MS > 0 && CALIBRATION_SAMPLES > 0, "Timing/sample count must be positive");
static_assert(X_DIRECTION == -1 || X_DIRECTION == 1, "X direction must be -1 or 1");
static_assert(Y_DIRECTION == -1 || Y_DIRECTION == 1, "Y direction must be -1 or 1");
Adafruit_MPU6050 mpu;
float biasY = 0, biasZ = 0;
unsigned long lastSample = 0, lastScroll = 0;
int previousScroll = 0;
bool wasConnected = false, sentLeft = false, sentRight = false;

struct Button {
  int pin;
  bool raw;
  bool pressed;
  unsigned long changedAt;
  void update(unsigned long now) {
    bool reading = digitalRead(pin) == LOW;
    if (reading != raw) {
      raw = reading;
      changedAt = now;
    }
    if (now - changedAt >= DEBOUNCE_MS) pressed = raw;
  }
};
Button leftButton = {LEFT_PIN, false, false, 0};
Button rightButton = {RIGHT_PIN, false, false, 0};
Button upButton = {UP_PIN, false, false, 0};
Button downButton = {DOWN_PIN, false, false, 0};

void sendClick(bool pressed, bool &sent, bool left) {
  if (pressed == sent) return;
#if CEDD_SIMULATION
  Serial.print(left ? "LEFT " : "RIGHT ");
  Serial.println(pressed ? "pressed" : "released");
#else
  uint8_t mask = left ? MOUSE_LEFT : MOUSE_RIGHT;
  if (pressed) bleMouse.press(mask);
  else bleMouse.release(mask);
#endif
  sent = pressed;
}

void setup() {
  Serial.begin(115200);
  pinMode(LEFT_PIN, INPUT_PULLUP);
  pinMode(RIGHT_PIN, INPUT_PULLUP);
  pinMode(UP_PIN, INPUT_PULLUP);
  pinMode(DOWN_PIN, INPUT_PULLUP);
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!mpu.begin(MPU_ADDRESS)) {
    Serial.println("MPU6050 not found: check power and I2C wiring.");
    while (true) delay(100);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("Calibration: keep sensor still for about 3 seconds.");
  delay(SENSOR_SETTLE_MS);
  for (int i = 0; i < CALIBRATION_SAMPLES; ++i) {
    sensors_event_t a, g, temperature;
    mpu.getEvent(&a, &g, &temperature);
    biasY += g.gyro.y;
    biasZ += g.gyro.z;
    delay(CALIBRATION_SAMPLE_MS);
  }
  biasY /= CALIBRATION_SAMPLES;
  biasZ /= CALIBRATION_SAMPLES;
  Serial.print("Gyro bias Y/Z (rad/s): ");
  Serial.print(biasY, 5);
  Serial.print(" / ");
  Serial.println(biasZ, 5);
  Serial.println("Calibration complete. Reset while still to recalibrate.");
#if CEDD_SIMULATION
  Serial.println("SIMULATION ready: adjust rotation Y/Z and press buttons.");
#else
  bleMouse.begin();
  Serial.println("Ready. Pair ESP32 BLE Mouse.");
#endif
}

void loop() {
  unsigned long now = millis();
  if (now - lastSample < SAMPLE_MS) return;
  lastSample = now;
  leftButton.update(now);
  rightButton.update(now);
  upButton.update(now);
  downButton.update(now);
#if CEDD_SIMULATION
  bool connected = true;
#else
  bool connected = bleMouse.isConnected();
#endif
  if (connected != wasConnected) {
    Serial.println(connected ? "Mouse connected" : "Mouse disconnected");
#if !CEDD_SIMULATION
    bleMouse.release(MOUSE_LEFT | MOUSE_RIGHT);
#endif
    sentLeft = false;
    sentRight = false;
    previousScroll = 0;
    wasConnected = connected;
  }
  if (!connected) return;
  sendClick(leftButton.pressed, sentLeft, true);
  sendClick(rightButton.pressed, sentRight, false);

  sensors_event_t a, g, temperature;
  mpu.getEvent(&a, &g, &temperature);
  float x = g.gyro.z - biasZ;
  float y = g.gyro.y - biasY;
  if (SWAP_AXES) {
    float temporary = x;
    x = y;
    y = temporary;
  }
  if (fabsf(x) < DEADZONE) x = 0;
  if (fabsf(y) < DEADZONE) y = 0;
  float sensitivity = SENSITIVITY * (1 + sqrtf(x*x + y*y) * 0.2f);
  int moveX = constrain((int)(X_DIRECTION*x*sensitivity), -127, 127);
  int moveY = constrain((int)(Y_DIRECTION*y*(sensitivity+2)), -127, 127);

  // Opposite scroll buttons cancel. Scroll repeats without blocking motion.
  int scroll = (int)upButton.pressed - (int)downButton.pressed;
  int wheel = 0;
  if (scroll != 0 && (scroll != previousScroll || now-lastScroll >= SCROLL_MS)) {
    wheel = scroll;
    lastScroll = now;
  }
  previousScroll = scroll;
#if CEDD_SIMULATION
  static unsigned long lastPrint = 0;
  if ((moveX || moveY) && now-lastPrint >= 100) {
    Serial.print("MOVE x=");
    Serial.print(moveX);
    Serial.print(" y=");
    Serial.println(moveY);
    lastPrint = now;
  }
  if (wheel) Serial.println(wheel > 0 ? "SCROLL up" : "SCROLL down");
#else
  if (moveX || moveY || wheel) bleMouse.move(moveX, moveY, wheel);
#endif
}
