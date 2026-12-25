#pragma once

#include "EZ-Template/api.hpp"
#include "api.h"

extern Drive chassis;

// Your motors, sensors, etc. should go here. Below are examples

// lift motor group
inline std::vector<pros::Motor> liftMotors = {pros::Motor(8), pros::Motor(-9)};
// CHANGED: Use references (&) instead of #define macros
inline pros::Motor& leftLift = liftMotors[0];
inline pros::Motor& rightLift = liftMotors[1];

// Claw motor and distance sensor used by the autonomous-only auto-claw.
inline std::vector <pros::Motor> clawMotor = {pros::Motor(7)};
inline pros::Motor& Claw = clawMotor[0];

inline pros::Distance AutoClawDistance(20);

// PNEUMATICS
//inline pros::adi::Pneumatics Clamp('A', false);
//inline pros::adi::Pneumatics Flipper('B', false);
