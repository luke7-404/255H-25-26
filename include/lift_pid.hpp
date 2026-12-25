#pragma once
// Autonomous-only lift positioning API.
// Targets passed to setLiftTier() are lift travel in inches.
void resetLiftPID();
// Starts moving and returns immediately, allowing drivetrain commands to run.
void setLiftTierAsync(double inches);

// Blocks until the most recent async target is reached.
void waitLiftTier();
// Blocking convenience version of setLiftTierAsync() + waitLiftTier().
void setLiftTier(double inches);
void stopLiftPID();
