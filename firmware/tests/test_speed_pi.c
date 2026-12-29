// Single-step checks of Pi_Step and Pulse_Rate.
// Expected values were worked out by hand from the control law, not copied from the output.
#include <math.h>
#include <stdio.h>
#include "speed_pi.h"

typedef struct { const char *name; float integral; int32_t target, measured; float newIntegral; uint16_t duty; } Case;

// ki * ts = 1, so the integral moves by the error in one period.
static const PiConfig config = {.kp = 2.0f, .ki = 10.0f, .outMax = 999.0f, .minTarget = 30};
static const float ts = 0.1f;

static const Case cases[] = {
  // name                                  I  target measured new I duty
  {"normal step",                        100,   100,   80,   120,  160},
  {"second step adds the error once",    120,   100,   80,   140,  180},
  {"hold the integral at the top",       900,   320,  100,   900,  999},
  {"leave the top when the error flips", 999,   100,  200,   899,  699},
  {"hold the integral at the bottom",     50,   100,  200,    50,    0},
  {"below the minimum target: stop",     500,    29,    0,     0,    0},
  {"at the minimum target: run",           0,    30,    0,    30,   90},
};

int main(void){
  int failures = 0;
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++){
    Case c = cases[i];
    PiState state = {c.integral};
    uint16_t duty = Pi_Step(&state, &config, c.target, c.measured, ts);
    if (duty != c.duty || fabsf(state.integral - c.newIntegral) > 0.01f){
      printf("FAIL %s: integral %.2f (expected %.2f), duty %u (expected %u)\n",
             c.name, (double)state.integral, (double)c.newIntegral, duty, c.duty);
      failures++;
    }
  }
  int32_t rate = Pulse_Rate(10, 65530, 200000); // 16 pulses across the counter wrap in 200 ms
  if (rate != 80){ printf("FAIL counter wrap: %ld (expected 80)\n", (long)rate); failures++; }
  printf("single step: %u checks, %d failed\n", (unsigned)(sizeof cases / sizeof cases[0]) + 1, failures);
  return failures != 0;
}
