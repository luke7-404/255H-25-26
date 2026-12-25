#include "main.h"
#include "auto_claw.hpp"

namespace {
constexpr int kObjectDistanceMm = 30;
constexpr int kLoopDelayMs = 20;
constexpr int kOpenTimeMs = 350;

// Claw motor test state; when true, the task runs the motor briefly on a
// timer to verify wiring/port without needing the distance sensor at all.
volatile bool autoClawRunning = false;
volatile bool openRequested = false;

void autoClawTask() {
  // Sensor-based auto-clamp: hold open while waiting, clamp on detection.
  while (autoClawRunning && !pros::competition::is_disabled()) {
    const int distance = AutoClawDistance.get();
    const bool sensorValid = distance >= 0 && distance != PROS_ERR;
    const bool objectDetected = sensorValid && distance <= kObjectDistanceMm;

    if (openRequested) {
      Claw.move(127);
      pros::delay(kOpenTimeMs);
      openRequested = false;
    } else if (objectDetected) {
      Claw.move(-127);
    } else {
      // Hold the claw open while waiting for an object.
      Claw.move(127);
    }

    pros::delay(kLoopDelayMs);
  }

  Claw.brake();
  autoClawRunning = false;
}
}  // namespace

void startAutoClaw() {
  if (autoClawRunning) return;
  openRequested = false;
  autoClawRunning = true;
  pros::Task::create(autoClawTask, TASK_PRIORITY_DEFAULT,
                     TASK_STACK_DEPTH_DEFAULT, "Auto claw");
}

void openAutoClaw() {
  if (autoClawRunning && pros::competition::is_autonomous()) {
    openRequested = true;
  }
}

void stopAutoClaw() {
  autoClawRunning = false;
  openRequested = false;
  Claw.move(0);
}
