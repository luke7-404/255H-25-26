#include "claw_rumble.hpp"

#include "main.h"

namespace {
constexpr int kObjectDistanceMm = 30;   // same detection threshold as auto-claw
constexpr int kRumbleIntervalMs = 700;  // rumble once every 0.7 s

volatile bool clawRumbleEnabled = false;  // starts OFF
bool rumbleTimerRunning = false;
uint32_t lastRumbleTime = 0;

void setRumbleEnabled(bool enabled) {
  if (clawRumbleEnabled == enabled) return;
  clawRumbleEnabled = enabled;

  // Reset the timer state on every toggle so the first rumble happens
  // immediately when a cup enters the claw.
  rumbleTimerRunning = false;
  lastRumbleTime = 0;
}
}  // namespace

void resetClawRumble() {
  // Called at the start of opcontrol so the feature is OFF every time driver
  // control starts (opcontrol restarts on re-enable; static init only happens
  // once per boot).
  clawRumbleEnabled = false;
  rumbleTimerRunning = false;
  lastRumbleTime = 0;
}

void updateClawRumble() {
  // Toggle: a fresh press of UP or DOWN flips it on, the next press flips it off.
  if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_UP) ||
      master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_DOWN)) {
    setRumbleEnabled(!clawRumbleEnabled);
  }

  if (!clawRumbleEnabled) return;

  const int distance = AutoClawDistance.get();
  const bool sensorValid = distance >= 0 && distance != PROS_ERR;
  const bool cupInClaw = sensorValid && distance <= kObjectDistanceMm;
  const uint32_t now = pros::millis();

  if (cupInClaw && !rumbleTimerRunning) {
    // Cup just entered the claw: rumble immediately, then start the 0.7 s cycle.
    master.rumble(".");
    rumbleTimerRunning = true;
    lastRumbleTime = now;
  } else if (rumbleTimerRunning) {
    if (!cupInClaw) {
      // Cup left the claw: stop the cycle until it re-enters.
      rumbleTimerRunning = false;
    } else if (now - lastRumbleTime >= kRumbleIntervalMs) {
      master.rumble(".");
      lastRumbleTime = now;
    }
  }
}
