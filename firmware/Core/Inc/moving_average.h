#ifndef MOVING_AVERAGE_H
#define MOVING_AVERAGE_H

// Moving average of the last FILTER_SIZE ADC results. Start with a zeroed struct.
// No register access: tests/test_moving_average.c compares both versions on a PC.
//
// phase3 does not filter the potentiometer. At a fixed position the target speed varied by
// 178 to 183 pulses/s (2026-12-29_phase3_can_pot.txt), and one encoder pulse is 5 pulses/s.
// Commands go out 4 times in 5 s, so a new target would need about 9 s to pass through 8 samples.

#include <stdint.h>

#define FILTER_SIZE 8

typedef struct {
  uint16_t buffer[FILTER_SIZE];
  uint32_t sum;   // at most FILTER_SIZE * 65535
  uint8_t index;
  uint8_t filled; // 0 until the first call
} MovingAverage;

// Running sum: one subtraction and one addition for any FILTER_SIZE.
// The first call fills the buffer with its value, so the output has no ramp from 0.
static inline uint16_t MovingAverage_Step(MovingAverage *state, uint16_t value){
  if (!state->filled){
    for (int i = 0; i < FILTER_SIZE; i++) state->buffer[i] = value;
    state->sum = (uint32_t)value * FILTER_SIZE;
    state->filled = 1;
  }
  state->sum -= state->buffer[state->index];
  state->sum += value;
  state->buffer[state->index] = value;
  state->index = (state->index + 1) % FILTER_SIZE;
  return (uint16_t)(state->sum / FILTER_SIZE);
}

// Version of Phase 2, kept as the reference: adds up the whole buffer on every call.
// The first FILTER_SIZE - 1 results are too low, because the buffer starts with zeros.
static inline uint16_t MovingAverage_StepLoop(MovingAverage *state, uint16_t value){
  state->buffer[state->index] = value;
  state->index = (state->index + 1) % FILTER_SIZE;
  uint32_t sum = 0;
  for (int i = 0; i < FILTER_SIZE; i++) sum += state->buffer[i];
  return (uint16_t)(sum / FILTER_SIZE);
}

#endif
