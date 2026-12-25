#include "main.h"

using namespace pros;
/////
// For installation, upgrading, documentations, and tutorials, check out our website!
// https://ez-robotics.github.io/EZ-Template/
/////

// These are out of 127
const int DRIVE_SPEED = 110;
const int TURN_SPEED = 90;
const int SWING_SPEED = 110;

///
// Constants
///
void default_constants() {
  // P, I, D, and Start I
  chassis.pid_drive_constants_set(19.9, 0.03, 95.0);          // Fwd/rev constants, used for odom and non odom motions
  chassis.pid_heading_constants_set(11.0, 0.0, 8.0);         // Holds the robot straight while going forward without odom
  chassis.pid_turn_constants_set(1.3, 0.00, 4.00, 10.0);     // Turn in place constants
  chassis.pid_swing_constants_set(6.0, 0.0, 65.0);           // Swing constants
  chassis.pid_odom_angular_constants_set(6.5, 0.0, 52.5);    // Angular control for odom motions
  chassis.pid_odom_boomerang_constants_set(5.8, 0.0, 32.5);  // Angular control for boomerang motions

  // Exit conditions
  chassis.pid_turn_exit_condition_set(100_ms, 3_deg, 100_ms, 4_deg, 100_ms, 100_ms);
  chassis.pid_swing_exit_condition_set(100_ms, 3_deg, 100_ms, 4_deg, 100_ms, 100_ms);
  chassis.pid_drive_exit_condition_set(100_ms, 1.0_in, 100_ms, 2_in, 100_ms, 100_ms);
  chassis.pid_odom_turn_exit_condition_set(90_ms, 3_deg, 250_ms, 7_deg, 500_ms, 750_ms);
  chassis.pid_odom_drive_exit_condition_set(90_ms, 1_in, 250_ms, 3_in, 500_ms, 750_ms);
  chassis.pid_turn_chain_constant_set(5_deg);
  chassis.pid_swing_chain_constant_set(5_deg);
  chassis.pid_drive_chain_constant_set(1_in);

  // Slew constants
  chassis.slew_turn_constants_set(3_deg, 80);
  chassis.slew_drive_constants_set(3_in, 80);
  chassis.slew_swing_constants_set(3_in, 80);

  // The amount that turns are prioritized over driving in odom motions
  // - if you have tracking wheels, you can run this higher.  1.0 is the max
  chassis.odom_turn_bias_set(0.9);

  chassis.odom_look_ahead_set(7_in);           // This is how far ahead in the path the robot looks at
  chassis.odom_boomerang_distance_set(16_in);  // This sets the maximum distance away from target that the carrot point can be
  chassis.odom_boomerang_dlead_set(0.625);     // This handles how aggressive the end of boomerang motions are

  chassis.pid_angle_behavior_set(ez::shortest);  // Changes the default behavior for turning, this defaults it to the shortest path there
}

// . . .
// Make your own autonomous functions here!
// . . .

//! Auto-claw test (no drivetrain or lift movement)
void Auton_Functions::AWP1(){
  resetLiftPID();
  setLiftTier(0);
  setLiftTier(5);
   setLiftTier(10);
  setLiftTier(15);
   setLiftTier(10);
  setLiftTier(5);
   setLiftTier(0);
}


void Auton_Functions::AWP2(){
chassis.pid_drive_set(15, 127, false, true);
 chassis.pid_wait();
 chassis.pid_turn_set(180, 127);
 chassis.pid_wait();
 chassis.pid_drive_set(15, 127, false, true);
 chassis.pid_wait();
 pros::delay(1000);

}

void Auton_Functions::Skills(){
  // Keep this routine alive so autonomous() doesn't end and let opcontrol
  // fight the auto-claw for the claw motor.
  startAutoClaw();
  while (!pros::competition::is_disabled()) {
    pros::delay(20);
  }
  stopAutoClaw();
}





//! RED FUNCTS


void Auton_Functions::RED_Auton::r1(){
  resetLiftPID();
  chassis.pid_drive_set(5, 127, false, true);
  chassis.pid_wait_until(5);
  chassis.pid_wait();
  chassis.pid_drive_set(-5, 127, false, true);
  chassis.pid_wait_until(-5);
  chassis.pid_wait();
  chassis.pid_drive_set(5, 127, false, true);
  chassis.pid_wait_until(5);
  chassis.pid_wait();
  chassis.pid_drive_set(-16, 60);
  chassis.pid_wait();
  chassis.pid_turn_set(90, 85);
  chassis.pid_wait();
  setLiftTierAsync(6);
  chassis.pid_drive_set(-16, 70, false, true);
  chassis.pid_wait();
   setLiftTier(1);
  Claw.move(127);
  pros::delay(100);
  chassis.pid_drive_set(11, 90, false, true);
  chassis.pid_wait();
  startAutoClaw();
  setLiftTierAsync(0);
  waitLiftTier();               // Lift settles BEFORE the turn so turn + climb
  chassis.pid_turn_set(35, 85); // don't fight each other for battery current
  chassis.pid_wait();
  chassis.pid_drive_set(-20, 90);
  chassis.pid_wait();
  chassis.pid_drive_set(-10, 80);
  chassis.pid_wait();
   setLiftTierAsync(9);
  waitLiftTier();               // Same: settle the lift, then turn
  chassis.pid_turn_set(180, 60);
  chassis.pid_wait();
  chassis.pid_drive_set(-19, 65);
  chassis.pid_wait();
  setLiftTier(0);
  stopAutoClaw();
  Claw.move(127); //!
  pros::delay(100);
  chassis.pid_drive_set(16, 60, false, true);
  chassis.pid_wait();
   startAutoClaw();
   chassis.pid_turn_set(130, 60);
  chassis.pid_wait();
  chassis.pid_drive_set(-32, 50);
  chassis.pid_wait();
   chassis.pid_turn_set(270, 60);
  chassis.pid_wait();
  setLiftTierAsync(15);
  pros::delay(300);            // Finish the lift climb while the robot is
  chassis.pid_drive_set(-18, 60);
  chassis.pid_wait();
  stopAutoClaw();
  Claw.move(127); //? CLaw.move(0);
  setLiftTierAsync(0);
  pros::delay(700);            // Finish the lift drop while the robot is
  chassis.pid_drive_set(18, 100); // already facing its next heading, not mid-turn
  chassis.pid_wait();
  pros::delay(1000);
} 


void Auton_Functions::RED_Auton::r2(){
resetLiftPID();
  chassis.pid_drive_set(5, 127, false, true);
  chassis.pid_wait_until(5);
  chassis.pid_wait();
  chassis.pid_drive_set(-5, 127, false, true);
  chassis.pid_wait_until(-5);
  chassis.pid_wait();
  chassis.pid_drive_set(5, 127, false, true);
  chassis.pid_wait_until(5);
  chassis.pid_wait();
  chassis.pid_drive_set(-15.5, 60);
  chassis.pid_wait();
  chassis.pid_turn_set(-90, 60);
  chassis.pid_wait();
  setLiftTierAsync(5);
  chassis.pid_drive_set(-17, 60, false, true);
  chassis.pid_wait();
   setLiftTier(2);
  Claw.move(127);
  pros::delay(100);
  chassis.pid_drive_set(17, 100, false, true);
  chassis.pid_wait();
  startAutoClaw();
   setLiftTierAsync(0);
   chassis.pid_turn_set(0, 95);
  chassis.pid_wait();
   chassis.pid_drive_set(-25, 60, false, true);
  chassis.pid_wait();
   setLiftTier(15);
   chassis.pid_drive_set(-14, 60, false, true);
  chassis.pid_wait();
  setLiftTier(10);
  stopAutoClaw();
  Claw.move(127);
  chassis.pid_drive_set(5, 60, false, true);
  chassis.pid_wait();
  pros::delay(1000);
}

void Auton_Functions::RED_Auton::r3(){
 
}

//? BLUE FUNCTS


void Auton_Functions::BLUE_Auton::b1(){
 
}


void Auton_Functions::BLUE_Auton::b2(){
    
}

void Auton_Functions::BLUE_Auton::b3(){
  
}