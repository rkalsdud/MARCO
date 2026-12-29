#include "speed_pi.h"

static float clampf(float value, float low, float high){
  if (value < low) return low;
  if (value > high) return high;
  return value;
}

uint16_t Pi_Step(PiState *state, const PiConfig *config, int32_t target, int32_t measured, float ts){
  if (target < config->minTarget){
    state->integral = 0.0f; // start from zero on the next run
    return 0;
  }

  float error = (float)(target - measured);
  float proportional = config->kp * error;
  float nextIntegral = state->integral + config->ki * error * ts;
  float wanted = proportional + nextIntegral;

  // Anti-windup: hold the integral while it would push the output further past a limit.
  uint8_t windsUp = (wanted > config->outMax && error > 0.0f) || (wanted < 0.0f && error < 0.0f);
  if (!windsUp) state->integral = clampf(nextIntegral, 0.0f, config->outMax);

  // Position form: the output is not integrated again.
  return (uint16_t)clampf(proportional + state->integral, 0.0f, config->outMax);
}

int32_t Pulse_Rate(uint16_t now, uint16_t before, uint32_t windowUs){
  uint16_t pulses = (uint16_t)(now - before);
  return (int32_t)((uint64_t)pulses * 1000000u / windowUs);
}
