// Compares the running sum of the moving average with the loop version.
#include <stdio.h>
#include "moving_average.h"

static int failed = 0, checks = 0;
static void check(const char *name, long got, long expected){
  checks++;
  if (got != expected){ failed++; printf("FAIL %s: got %ld, expected %ld\n", name, got, expected); }
}

// Fixed seed, so a failure can be repeated.
static uint32_t seed = 20261229;
static uint16_t random12(void){
  seed = seed * 1664525U + 1013904223U;
  return (uint16_t)(seed >> 20);
}

int main(void){
  long compared = 0, different = 0, outside = 0;
  for (int run = 0; run < 2000; run++){
    MovingAverage a = {0}, b = {0};
    uint16_t last[FILTER_SIZE] = {0};
    for (int n = 0; n < 100; n++){
      uint16_t v = random12();
      last[n % FILTER_SIZE] = v;
      uint16_t fast = MovingAverage_Step(&a, v), loop = MovingAverage_StepLoop(&b, v);
      if (n < FILTER_SIZE - 1) continue;
      compared++;
      different += fast != loop;
      uint16_t low = last[0], high = last[0];
      for (int i = 1; i < FILTER_SIZE; i++){
        if (last[i] < low) low = last[i];
        if (last[i] > high) high = last[i];
      }
      outside += fast < low || fast > high;
    }
  }
  check("compared outputs", compared, 2000L * (100 - FILTER_SIZE + 1));
  check("same from the 8th call on", different, 0);
  check("inside the window's range", outside, 0);

  MovingAverage a = {0}, b = {0};
  check("running sum, 1st call", MovingAverage_Step(&a, 4095), 4095);
  check("loop, 1st call", MovingAverage_StepLoop(&b, 4095), 511);
  for (int n = 2; n <= 7; n++){ MovingAverage_Step(&a, 4095); MovingAverage_StepLoop(&b, 4095); }
  check("loop, 8th call", MovingAverage_StepLoop(&b, 4095), 4095);
  uint32_t max = 0;
  for (int n = 0; n < 1000; n++){ MovingAverage_Step(&a, 4095); if (a.sum > max) max = a.sum; }
  check("largest sum", max, 32760);

  // A step from 0 to 800 rises by 100 per call and is complete at the 8th.
  MovingAverage c = {0};
  check("step, before", MovingAverage_Step(&c, 0), 0);
  for (int n = 1; n <= 8; n++) check("step", MovingAverage_Step(&c, 800), 100 * n);

  printf("moving average: %ld outputs compared, %ld different; %d checks, %d failed\n",
         compared, different, checks, failed);
  return failed != 0;
}
