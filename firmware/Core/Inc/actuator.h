#ifndef ACTUATOR_H
#define ACTUATOR_H

// Actuator logic without any register or clock access, so that it also builds on a PC
// (firmware/tests). Do not include device headers here.

#include <stdint.h>
#include "speed_pi.h"

#define DIR_STOP     0
#define DIR_FORWARD  1
#define DIR_REVERSE  2

#define MAX_DUTY 999 // TIM3 ARR

// Top of the speed target range, in encoder pulses per second.
// Measured open loop without load, 6 V adapter (motor voltage not measured): 320 at duty 803, 410-415 at duty 998 (2026-12-27).
#define MAX_TARGET_PULSES 320

typedef struct {
  PiConfig pi;
  int32_t startTarget; // a stopped motor starts at this target; it stops below pi.minTarget
  int32_t maxTarget;   // larger targets are cut to this
} ActuatorConfig;

typedef struct {
  PiState pi;
  uint8_t direction;
  uint8_t running;
} ActuatorState;

typedef struct {
  uint8_t direction; // DIR_STOP: the driver must be off
  uint16_t target;   // target given to the PI step, 0 when stopped
  uint16_t duty;
} ActuatorOutput;

extern const ActuatorConfig actuatorConfig;

// One control period. An unknown direction is treated as DIR_STOP.
ActuatorOutput Actuator_Step(ActuatorState *state, const ActuatorConfig *config,
                             uint8_t direction, uint16_t target, int32_t measured, float ts);

#endif
