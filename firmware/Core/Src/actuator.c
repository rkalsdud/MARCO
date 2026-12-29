#include "actuator.h"

// kp = tau / (K * lambda), ki = 1 / (K * lambda).
// Measured without load on 2026-12-29 by Phase1_Measure(): tau 0.060 s (0 -> 800, median of 3),
// K 0.466 pulse/s per duty (280 to 999). lambda 1.0 s is a choice, slower than needed for margin.
const ActuatorConfig actuatorConfig = {
  .pi = {
    .kp = 0.060f / (0.466f * 1.0f),
    .ki = 1.0f / (0.466f * 1.0f),
    .outMax = MAX_DUTY,
    .minTarget = 30,
  },
  .startTarget = 40, // 10 above minTarget, so a potentiometer jittering at the limit does not toggle the motor
  .maxTarget = MAX_TARGET_PULSES,
};

ActuatorOutput Actuator_Step(ActuatorState *state, const ActuatorConfig *config,
                             uint8_t direction, uint16_t target, int32_t measured, float ts){
  if (direction != DIR_FORWARD && direction != DIR_REVERSE) direction = DIR_STOP;
  if (direction != state->direction){
    state->direction = direction;
    state->running = 0;
    state->pi.integral = 0.0f;
  }

  int32_t wanted = target > config->maxTarget ? config->maxTarget : target;
  if (direction == DIR_STOP) state->running = 0;
  else if (state->running) state->running = wanted >= config->pi.minTarget;
  else state->running = wanted >= config->startTarget;
  if (!state->running) wanted = 0;

  ActuatorOutput output = { .direction = direction, .target = (uint16_t)wanted };
  output.duty = Pi_Step(&state->pi, &config->pi, wanted, measured, ts); // 0 also clears the integral
  return output;
}
