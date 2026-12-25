#pragma once
// Auto-claw controls are intentionally separate from driver-control behavior.
// Call startAutoClaw() from autonomous, then request an opening with
// openAutoClaw(). The sensor reading is in millimeters.
void startAutoClaw();
void openAutoClaw();
void stopAutoClaw();
