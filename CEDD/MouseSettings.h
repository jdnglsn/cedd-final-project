#pragma once
#include <math.h>
#include <stdio.h>
#include <string.h>
#if !CEDD_SIMULATION
#include <Preferences.h>
#endif

// What a physical button can do. The numbers are sent/stored as-is, and the
// configurator's dropdown uses the same order. Click actions must stay first
// (ACTION_LEFT..ACTION_FORWARD) because the firmware loops over them.
enum ButtonAction {
  ACTION_LEFT = 0,
  ACTION_RIGHT,
  ACTION_MIDDLE,
  ACTION_BACK,
  ACTION_FORWARD,
  ACTION_SCROLL_UP,
  ACTION_SCROLL_DOWN,
  ACTION_CLUTCH,
  ACTION_DISABLED,
  ACTION_COUNT
};

constexpr int BUTTON_COUNT = 4; // physical buttons: left, right, up, down pins

struct MouseSettings {
  float sensitivity;
  float deadzone;
  int swapAxes;
  int xDirection;
  int yDirection;
  int buttonMap[BUTTON_COUNT]; // action for each physical button
};

constexpr MouseSettings DEFAULT_SETTINGS = {
    5.0f, 0.03f, 0, -1, 1,
    {ACTION_LEFT, ACTION_RIGHT, ACTION_SCROLL_UP, ACTION_SCROLL_DOWN}};
MouseSettings mouseSettings = DEFAULT_SETTINGS;

bool validSettings(const MouseSettings &s) {
  for (int i = 0; i < BUTTON_COUNT; ++i) {
    if (s.buttonMap[i] < 0 || s.buttonMap[i] >= ACTION_COUNT) return false;
  }
  return isfinite(s.sensitivity) && s.sensitivity >= 0.5f && s.sensitivity <= 20.0f &&
         isfinite(s.deadzone) && s.deadzone >= 0 && s.deadzone <= 1 &&
         (s.swapAxes == 0 || s.swapAxes == 1) &&
         (s.xDirection == -1 || s.xDirection == 1) &&
         (s.yDirection == -1 || s.yDirection == 1);
}

#if !CEDD_SIMULATION
Preferences settingsStore;
// Set by "CEDD CALIBRATE"; CEDD.ino's loop() does the work and replies "CEDD OK".
bool recalibrateRequested = false;

void loadSettings() {
  if (!settingsStore.begin("cedd", false)) return;
  MouseSettings stored;
  // v2 key: the struct grew (buttonMap), so old "settings-v1" data is ignored.
  if (settingsStore.getBytesLength("settings-v2") == sizeof(stored) &&
      settingsStore.getBytes("settings-v2", &stored, sizeof(stored)) == sizeof(stored) &&
      validSettings(stored)) mouseSettings = stored;
}

void handleSettingsCommand(const char *line) {
  if (strcmp(line, "CEDD GET") == 0) {
    Serial.printf("CEDD SETTINGS %.3f %.3f %d %d %d %d %d %d %d\n", mouseSettings.sensitivity,
                  mouseSettings.deadzone, mouseSettings.swapAxes,
                  mouseSettings.xDirection, mouseSettings.yDirection,
                  mouseSettings.buttonMap[0], mouseSettings.buttonMap[1],
                  mouseSettings.buttonMap[2], mouseSettings.buttonMap[3]);
  } else if (strncmp(line, "CEDD SET ", 9) == 0) {
    MouseSettings next;
    char extra;
    // Directions and swap are parsed as floats first to reject out-of-range integers.
    float swap, x, y;
    if (sscanf(line + 9, "%f %f %f %f %f %d %d %d %d %c", &next.sensitivity, &next.deadzone,
               &swap, &x, &y, &next.buttonMap[0], &next.buttonMap[1],
               &next.buttonMap[2], &next.buttonMap[3], &extra) != 9 ||
        (swap != 0 && swap != 1) || (x != -1 && x != 1) || (y != -1 && y != 1)) {
      Serial.println("CEDD ERROR invalid settings");
      return;
    }
    next.swapAxes = swap;
    next.xDirection = x;
    next.yDirection = y;
    if (!validSettings(next)) {
      Serial.println("CEDD ERROR settings out of range");
      return;
    }
    mouseSettings = next;
    Serial.println("CEDD OK");
  } else if (strcmp(line, "CEDD SAVE") == 0) {
    if (settingsStore.putBytes("settings-v2", &mouseSettings, sizeof(mouseSettings)) ==
        sizeof(mouseSettings)) Serial.println("CEDD OK");
    else Serial.println("CEDD ERROR could not save settings");
  } else if (strcmp(line, "CEDD DEFAULTS") == 0) {
    mouseSettings = DEFAULT_SETTINGS;
    Serial.println("CEDD OK");
  } else if (strcmp(line, "CEDD CALIBRATE") == 0) {
    recalibrateRequested = true; // reply is sent after calibration finishes
  } else {
    Serial.println("CEDD ERROR unknown command");
  }
}

void pollSettingsSerial() {
  static char buffer[96];
  static size_t length = 0;
  static bool discard = false;
  // Bound work per loop to keep mouse sampling responsive.
  for (int remaining = 32; remaining > 0 && Serial.available(); --remaining) {
    char c = Serial.read();
    if (c == '\n') {
      buffer[length] = '\0';
      if (discard) Serial.println("CEDD ERROR invalid command line");
      else if (length) handleSettingsCommand(buffer);
      length = 0;
      discard = false;
    } else if (c != '\r') {
      if (c < 32 || length >= sizeof(buffer) - 1) discard = true;
      else if (!discard) buffer[length++] = c;
    }
  }
}
#endif
