#pragma once
#include <math.h>
#include <stdio.h>
#include <string.h>
#if !CEDD_SIMULATION
#include <Preferences.h>
#endif

struct MouseSettings {
  float sensitivity;
  float deadzone;
  int swapAxes;
  int xDirection;
  int yDirection;
};

constexpr MouseSettings DEFAULT_SETTINGS = {5.0f, 0.03f, 0, -1, 1};
MouseSettings mouseSettings = DEFAULT_SETTINGS;

bool validSettings(const MouseSettings &s) {
  return isfinite(s.sensitivity) && s.sensitivity >= 0.5f && s.sensitivity <= 20.0f &&
         isfinite(s.deadzone) && s.deadzone >= 0 && s.deadzone <= 1 &&
         (s.swapAxes == 0 || s.swapAxes == 1) &&
         (s.xDirection == -1 || s.xDirection == 1) &&
         (s.yDirection == -1 || s.yDirection == 1);
}

#if !CEDD_SIMULATION
Preferences settingsStore;

void loadSettings() {
  if (!settingsStore.begin("cedd", false)) return;
  MouseSettings stored;
  if (settingsStore.getBytesLength("settings-v1") == sizeof(stored) &&
      settingsStore.getBytes("settings-v1", &stored, sizeof(stored)) == sizeof(stored) &&
      validSettings(stored)) mouseSettings = stored;
}

void handleSettingsCommand(const char *line) {
  if (strcmp(line, "CEDD GET") == 0) {
    Serial.printf("CEDD SETTINGS %.3f %.3f %d %d %d\n", mouseSettings.sensitivity,
                  mouseSettings.deadzone, mouseSettings.swapAxes,
                  mouseSettings.xDirection, mouseSettings.yDirection);
  } else if (strncmp(line, "CEDD SET ", 9) == 0) {
    MouseSettings next;
    char extra;
    // Directions and swap are parsed as floats first to reject out-of-range integers.
    float swap, x, y;
    if (sscanf(line + 9, "%f %f %f %f %f %c", &next.sensitivity, &next.deadzone,
               &swap, &x, &y, &extra) != 5 ||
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
    if (settingsStore.putBytes("settings-v1", &mouseSettings, sizeof(mouseSettings)) ==
        sizeof(mouseSettings)) Serial.println("CEDD OK");
    else Serial.println("CEDD ERROR could not save settings");
  } else if (strcmp(line, "CEDD DEFAULTS") == 0) {
    mouseSettings = DEFAULT_SETTINGS;
    Serial.println("CEDD OK");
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
