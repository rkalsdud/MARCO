#ifndef SPEED_PI_H
#define SPEED_PI_H

// Speed controller logic without any register or clock access, so that it also
// builds on a PC (firmware/tests). Do not include device headers here.

#include <stdint.h>

typedef struct {
  float kp;          // duty per (pulse/s)
  float ki;          // duty per (pulse/s) per second
  float outMax;      // upper limit of both the output and the integral term, in duty
  int32_t minTarget; // targets below this are treated as 0 (stop)
} PiConfig;

typedef struct {
  float integral;    // integral term in duty, already multiplied by ki
} PiState;

// One control period. Returns the duty (0 to outMax, fraction dropped).
uint16_t Pi_Step(PiState *state, const PiConfig *config, int32_t target, int32_t measured, float ts);

// Pulses per second from two 16-bit counts taken windowUs (not 0) apart. Survives one counter wrap.
int32_t Pulse_Rate(uint16_t now, uint16_t before, uint32_t windowUs);

#endif
