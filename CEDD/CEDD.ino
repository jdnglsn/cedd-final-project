// 1 for Wokwi, 0 for Bluetooth hardware.
#ifndef CEDD_SIMULATION
#define CEDD_SIMULATION 0
#endif
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <math.h>
#include "MouseSettings.h"
#if !CEDD_SIMULATION
#include <BleMouse.h>
BleMouse bleMouse("ESP32 BLE Mouse");
#endif

// Gyro readings and deadzone are in radians/second.
constexpr int SDA_PIN = 21, SCL_PIN = 22;
constexpr int LEFT_PIN = 18, RIGHT_PIN = 19, UP_PIN = 14, DOWN_PIN = 27;
constexpr unsigned long SAMPLE_MS = 5, DEBOUNCE_MS = 25, SCROLL_MS = 150;
constexpr unsigned long SENSOR_SETTLE_MS = 1000;
constexpr int CALIBRATION_SAMPLES = 400;
constexpr unsigned long CALIBRATION_SAMPLE_MS = 5;
constexpr uint8_t MPU_ADDRESS = 0x68; // AD0 low
static_assert(SAMPLE_MS > 0 && CALIBRATION_SAMPLES > 0, "Timing/sample count must be positive");
Adafruit_MPU6050 mpu;
float biasY = 0, biasZ = 0;
unsigned long lastSample = 0, lastScroll = 0;
int previousScroll = 0;
bool wasConnected = false;
bool sentAction[ACTION_COUNT] = {}; // which click-type actions are currently held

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
// Order matches mouseSettings.buttonMap: left, right, up, down.
Button buttons[BUTTON_COUNT] = {
  {LEFT_PIN, false, false, 0},
  {RIGHT_PIN, false, false, 0},
  {UP_PIN, false, false, 0},
  {DOWN_PIN, false, false, 0},
};

#if CEDD_SIMULATION
const char *const ACTION_NAMES[ACTION_COUNT] = {
  "LEFT", "RIGHT", "MIDDLE", "BACK", "FORWARD",
  "SCROLL UP", "SCROLL DOWN", "CLUTCH", "DISABLED"
};
#else
uint8_t clickMask(int action) {
  switch (action) {
    case ACTION_LEFT: return MOUSE_LEFT;
    case ACTION_RIGHT: return MOUSE_RIGHT;
    case ACTION_MIDDLE: return MOUSE_MIDDLE;
    case ACTION_BACK: return MOUSE_BACK;
    case ACTION_FORWARD: return MOUSE_FORWARD;
    default: return 0;
  }
}
#endif

// Press or release a click-type action (left/right/middle/back/forward).
void sendAction(int action, bool pressed) {
#if CEDD_SIMULATION
  Serial.print(ACTION_NAMES[action]);
  Serial.println(pressed ? " pressed" : " released");
#else
  uint8_t mask = clickMask(action);
  if (!mask) return;
  if (pressed) bleMouse.press(mask);
  else bleMouse.release(mask);
#endif
}

// Measures gyro bias while the sensor is still. Used at startup and by
// the configurator's Recalibrate button (CEDD CALIBRATE).
void calibrateGyro(unsigned long settleMs) {
  delay(settleMs);
  float sumY = 0, sumZ = 0;
  for (int i = 0; i < CALIBRATION_SAMPLES; ++i) {
    sensors_event_t a, g, temperature;
    mpu.getEvent(&a, &g, &temperature);
    sumY += g.gyro.y;
    sumZ += g.gyro.z;
    delay(CALIBRATION_SAMPLE_MS);
  }
  biasY = sumY / CALIBRATION_SAMPLES;
  biasZ = sumZ / CALIBRATION_SAMPLES;
  Serial.print("Gyro bias Y/Z (rad/s): ");
  Serial.print(biasY, 5);
  Serial.print(" / ");
  Serial.println(biasZ, 5);
}

void setup() {
  Serial.begin(115200);
#if !CEDD_SIMULATION
  loadSettings();
#endif
  for (int i = 0; i < BUTTON_COUNT; ++i) pinMode(buttons[i].pin, INPUT_PULLUP);
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!mpu.begin(MPU_ADDRESS)) {
    Serial.println("MPU6050 not found: check power and I2C wiring.");
    while (true) delay(100);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("Calibration: keep sensor still for about 3 seconds.");
  calibrateGyro(SENSOR_SETTLE_MS);
  Serial.println("Calibration complete. Use Recalibrate in the configurator to redo it.");
#if CEDD_SIMULATION
  Serial.println("SIMULATION ready: adjust rotation Y/Z and press buttons.");
#else
  bleMouse.begin();
  Serial.println("Ready. Pair ESP32 BLE Mouse.");
#endif
}

void loop() {
#if !CEDD_SIMULATION
  pollSettingsSerial();
  if (recalibrateRequested) {
    recalibrateRequested = false;
    Serial.println("Recalibrating: keep sensor still for about 3 seconds.");
    calibrateGyro(SENSOR_SETTLE_MS);
    Serial.println("CEDD OK"); // tells the configurator it is done
    return;
  }
#endif
  unsigned long now = millis();
  if (now - lastSample < SAMPLE_MS) return;
  lastSample = now;
  for (int i = 0; i < BUTTON_COUNT; ++i) buttons[i].update(now);
#if CEDD_SIMULATION
  bool connected = true;
#else
  bool connected = bleMouse.isConnected();
#endif
  if (connected != wasConnected) {
    Serial.println(connected ? "Mouse connected" : "Mouse disconnected");
#if !CEDD_SIMULATION
    bleMouse.release(MOUSE_LEFT | MOUSE_RIGHT | MOUSE_MIDDLE | MOUSE_BACK | MOUSE_FORWARD);
#endif
    for (int a = 0; a < ACTION_COUNT; ++a) sentAction[a] = false;
    previousScroll = 0;
    wasConnected = connected;
  }
  if (!connected) return;

  // Work out which actions are active from the buttons held right now.
  // Several buttons mapped to the same action simply share it.
  bool active[ACTION_COUNT] = {};
  for (int i = 0; i < BUTTON_COUNT; ++i) {
    if (buttons[i].pressed) active[mouseSettings.buttonMap[i]] = true;
  }
  // Click-type actions: send press/release only when the state changes.
  for (int a = ACTION_LEFT; a <= ACTION_FORWARD; ++a) {
    if (active[a] != sentAction[a]) {
      sendAction(a, active[a]);
      sentAction[a] = active[a];
    }
  }
  bool clutch = active[ACTION_CLUTCH];
#if CEDD_SIMULATION
  static bool lastClutch = false;
  if (clutch != lastClutch) Serial.println(clutch ? "CLUTCH on" : "CLUTCH off");
  lastClutch = clutch;
#endif

  sensors_event_t a, g, temperature;
  mpu.getEvent(&a, &g, &temperature);
  float x = g.gyro.z - biasZ;
  float y = g.gyro.y - biasY;
  if (mouseSettings.swapAxes) {
    float temporary = x;
    x = y;
    y = temporary;
  }
  if (fabsf(x) < mouseSettings.deadzone) x = 0;
  if (fabsf(y) < mouseSettings.deadzone) y = 0;
  float sensitivity = mouseSettings.sensitivity * (1 + sqrtf(x*x + y*y) * 0.2f);
  int moveX = constrain((int)(mouseSettings.xDirection*x*sensitivity), -127, 127);
  int moveY = constrain((int)(mouseSettings.yDirection*y*(sensitivity+2)), -127, 127);
  //For Clutch: pointer stays frozen while held, like lifting a normal mouse.
  if (clutch) moveX = moveY = 0;

  // Opposite scroll actions cancel. Scroll repeats without blocking motion.
  int scroll = (int)active[ACTION_SCROLL_UP] - (int)active[ACTION_SCROLL_DOWN];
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
