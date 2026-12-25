#pragma once
// Interview rumble feature: when enabled (toggle via a single press of UP or
// DOWN on the master controller), the controller rumbles every 0.7 s while a
// cup is within the claw. Starts OFF.
void resetClawRumble();  // call once at the start of opcontrol
void updateClawRumble();  // call every loop of opcontrol
