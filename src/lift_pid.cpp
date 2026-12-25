#include "lift_pid.hpp"

#include <cmath>
#include <cstdio>

#include "main.h"

namespace {
//! Check the lift drum and lift gear ratio(should be right)
constexpr double LIFT_DRUM_DIAMETER_IN = 0.75;
constexpr double LIFT_GEAR_RATIO = 1.0;
constexpr double DEGREES_PER_INCH =
    360.0 * LIFT_GEAR_RATIO / (3.14159265358979323846 * LIFT_DRUM_DIAMETER_IN);

// Shared-spool lift: both motors are mechanically coupled and must be treated as
// a single axis. Do not use a differential encoder calculation here.

//* Variables
constexpr double KP = 13.0;
constexpr double KI = 0.04;
constexpr double KD = 3.0;
// Outputs are capped well below 127 on purpose: a turn-in-place already pulls
// the drive motors near stall current. Running the lift bang-bang at full
// power on top of that sags the battery, which shows up as drivetrain wiggle
// during turns. If the lift becomes too slow to reach a tier, raise these a
// little at a time and re-test turns.
constexpr double MAX_OUTPUT = 90.0;  //*Max speed of the motors
constexpr double MIN_OUTPUT = 20.0;  //*Slowest the motors will run (small anti-stiction floor)
constexpr double HOLD_OUTPUT = 30.0; //*Max output used to hold position inside the tolerance band
constexpr double GRAVITY_FF_UP = 45.0; //*Upward feed-forward added whenever the lift needs to go up/hold (gravity assist)
constexpr double POSITION_TOLERANCE_IN = 0.30;
constexpr double VELOCITY_TOLERANCE_IN_PER_SEC = 3.0;
constexpr int LOOP_MS = 10;
constexpr int SETTLE_MS = 300;
constexpr int MAX_MOVE_TIME_MS = 5000;
constexpr double NEAR_TARGET_IN = 0.8;      //* Band where PID replaces bang-bang
constexpr double APPROACH_OUTPUT_UP = 60.0; //* Controlled climb speed near target
constexpr double DESCEND_OUTPUT = 70.0;     //* Powered descent speed (gravity assists)
constexpr bool LIFT_DEBUG = true;
constexpr int LIFT_DEBUG_INTERVAL_MS = 100;

//* Bools and callbacks
// Generation counter: incrementing it tells any currently-running lift task
// to exit on its next loop check. A shared bool cannot work here because
// spawning a new task re-enables it before the old task wakes from its
// pros::delay(), so the old task never sees the "stop" and two PID loops
// end up fighting over the same motors (causes lift/drivetrain wiggle).
volatile int liftRunGeneration = 0;
volatile int activeLiftTasks = 0;
pros::Task* liftTask = nullptr;
double liftTarget = 0.0;

double liftPositionInches();
void commandLift(double output);

//* PID Loop
void liftPidLoop(void*) {
  //*Specific variables for the loop
  const int myGeneration = liftRunGeneration;  // killed when this no longer matches
  double integral = 0.0;
  int settledTime = 0;
  int moveTime = 0;
  double lastPosition = liftPositionInches();  // per-task, NOT static (shared state between two live tasks caused velocity spikes)

  // The task is started by autonomous code, but do not gate the control loop
  // on the competition status. That status can briefly be false while the
  // autonomous callback is starting (and it also prevents bench testing).
  while (myGeneration == liftRunGeneration && moveTime < MAX_MOVE_TIME_MS) {

    const double position = liftPositionInches();
    const double error = liftTarget - position;
    // Velocity in in/sec derived from measured position change, not error
    // change. Using error caused a spurious velocity spike every time the
    // target changed, kicking the D term and making the lift jitter at start.
    const double velocity =
        (position - lastPosition) * 1000.0 / static_cast<double>(LOOP_MS);
    lastPosition = position;

    if (std::fabs(error) < 2.0) integral += error * LOOP_MS / 1000.0;
    else integral = 0.0;
    integral = std::fmax(-100.0, std::fmin(100.0, integral));


    double output = KP * error + KI * integral - KD * velocity;

    if (std::fabs(error) > NEAR_TARGET_IN) {
      // Far from target: constant-speed bang-bang toward the target. Climbing
      // gets full power to overcome gravity quickly; descending gets a
      // moderate powered descent so it doesn't slam or stall.
      if (error > 0.0) {
        output = MAX_OUTPUT;
      } else {
        output = -DESCEND_OUTPUT;
      }
    } else if (error > 0.0) {
      // Final climb into the target: crawl up at a controlled speed instead
      // of PID trim, so there's no slow creep/pause at the top.
      output = APPROACH_OUTPUT_UP;
    }

    if (std::fabs(error) > POSITION_TOLERANCE_IN) {
      const double minimum = output < 0.0 ? -MIN_OUTPUT : MIN_OUTPUT;
      if (std::fabs(output) < MIN_OUTPUT) output = minimum;
    } else {
      // Inside the tolerance band: break out immediately and let HOLD brake
      // mode carry the load. Any powered correction here (PID trim, gravity
      // FF) caused shake while waiting at the tier.
      commandLift(0.0);
      leftLift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
      rightLift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
      leftLift.brake();
      rightLift.brake();
      break;
    }

    output = std::fmax(-MAX_OUTPUT, std::fmin(MAX_OUTPUT, output));

    if (LIFT_DEBUG && (moveTime % LIFT_DEBUG_INTERVAL_MS == 0 || std::fabs(error) > 5.0)) {
            printf("LIFT t=%4d pos=%6.2f tgt=%6.2f err=%6.2f vel=%7.2f out=%5.1f settle=%d\n",
             moveTime, position, liftTarget, error, velocity, output, settledTime);
    }

    commandLift(output);

    if (std::fabs(error) <= POSITION_TOLERANCE_IN &&
        std::fabs(velocity) <= VELOCITY_TOLERANCE_IN_PER_SEC) {
      settledTime += LOOP_MS;
      if (settledTime >= SETTLE_MS) break;
    } else settledTime = 0;

    moveTime += LOOP_MS;
    pros::delay(LOOP_MS);
  }

  commandLift(0.0);
  leftLift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
  rightLift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
  leftLift.brake();
  rightLift.brake();
  activeLiftTasks--;
}

double liftPositionInches() {
  // With a shared spool between both lift motors, the lift height is based on the
  // average shaft motion, not the difference between the two motor encoders.
  const double averagePosition = (leftLift.get_position() + rightLift.get_position()) / 2.0;
  return averagePosition / DEGREES_PER_INCH;
}

void commandLift(double output) {
  // Both motors move together on a shared spool. Their sign is handled by the
  // physical mounting, so we apply one common output to both.
  leftLift.move(static_cast<int>(output));
  rightLift.move(static_cast<int>(output));
}

}  // namespace
void resetLiftPID() {
  stopLiftPID();
  leftLift.tare_position();
  rightLift.tare_position();
  leftLift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
  rightLift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
}

void setLiftTierAsync(double inches) {
  // Kill any running lift task by bumping the generation. The old task exits
  // on its next loop check (within LOOP_MS) without us having to wait on or
  // delete the task object, which would block.
  liftRunGeneration++;
  leftLift.brake();
  rightLift.brake();
  liftTarget = inches;
  if (LIFT_DEBUG) {
    printf("LIFT >>> new tier target: %.2f in\n", inches);
  }
  activeLiftTasks++;
  liftTask = new pros::Task(liftPidLoop, nullptr, TASK_PRIORITY_DEFAULT,
                            TASK_STACK_DEPTH_DEFAULT, "lift PID");
}

void waitLiftTier() {
  while (activeLiftTasks > 0) pros::delay(10);
}

void setLiftTier(double inches) {
  setLiftTierAsync(inches);
  waitLiftTier();
}

void stopLiftPID() {
  liftRunGeneration++;  // Signal any running task to exit on its next loop.
  liftTask = nullptr;   // Let the task exit on its own; deleting it blocks.
  commandLift(0.0);
  leftLift.brake();
  rightLift.brake();
}
