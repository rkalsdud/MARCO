#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>

typedef struct {
  uint32_t period;   // control period number, one per 100 ms
  uint8_t direction; // written to the driver; not measured, the encoder counts one channel only
  uint16_t target;   // pulses per second, 0 when stopped
  int32_t measured;  // pulses per second over the last two periods
  uint16_t duty;
  uint32_t saveUs;   // from the timer update to the saved count
  uint32_t pwmUs;    // from the saved count to the PWM write
  uint32_t missed;   // periods missed since the start
} MotorReport;

// The only way in for a speed command. May be called from an ISR.
// nowMs is stored for the command timeout (Phase 3.7 task 19), which does not exist yet:
// the last target stays active when commands stop.
void Actuator_SetTarget(uint8_t direction, uint16_t targetSpeed, uint32_t nowMs);

// Call from the main loop after ControlTick_Start(). Returns 1 after one control period has been
// calculated and written to the motor driver, 0 when none is due.
uint8_t MotorControl_Run(MotorReport *report);

void MotorControl_PrintHeader(void);
void MotorControl_Print(const MotorReport *report);

#endif
