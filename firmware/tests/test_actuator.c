// Checks of Actuator_Step: direction, stop, limits, start and stop thresholds.
#include <stdio.h>
#include "actuator.h"

static int failed = 0, checks = 0;
static void check(const char *name, long got, long expected){
  checks++;
  if (got != expected){ failed++; printf("FAIL %s: got %ld, expected %ld\n", name, got, expected); }
}

static ActuatorOutput step(ActuatorState *s, uint8_t direction, uint16_t target, int32_t measured){
  return Actuator_Step(s, &actuatorConfig, direction, target, measured, 0.1f);
}

int main(void){
  ActuatorState s = {0};
  check("39 does not start", step(&s, DIR_FORWARD, 39, 0).target, 0);
  check("40 starts", step(&s, DIR_FORWARD, 40, 0).target, 40);
  check("30 keeps running", step(&s, DIR_FORWARD, 30, 0).target, 30);
  check("29 stops", step(&s, DIR_FORWARD, 29, 0).target, 0);
  check("39 after a stop", step(&s, DIR_FORWARD, 39, 0).target, 0);
  check("above the range", step(&s, DIR_FORWARD, 65535, 0).target, MAX_TARGET_PULSES);

  s = (ActuatorState){0};
  long fresh = step(&s, DIR_FORWARD, 320, 0).duty;
  for (int i = 0; i < 50; i++) step(&s, DIR_FORWARD, 320, 0);
  check("integral has grown", step(&s, DIR_FORWARD, 320, 0).duty > 900, 1);
  ActuatorOutput out = step(&s, DIR_STOP, 320, 100);
  check("stop wins over the target", out.duty, 0);
  check("stop turns the driver off", out.direction, DIR_STOP);
  check("restart from zero", step(&s, DIR_FORWARD, 320, 0).duty, fresh);

  for (int i = 0; i < 50; i++) step(&s, DIR_FORWARD, 320, 0);
  out = step(&s, DIR_REVERSE, 320, 0);
  check("reversal from zero", out.duty, fresh);
  check("reversal direction", out.direction, DIR_REVERSE);
  for (int i = 0; i < 50; i++) step(&s, DIR_REVERSE, 320, 0);
  out = step(&s, 7, 320, 0);
  check("unknown direction stops", out.duty + out.direction, 0);

  printf("actuator: %d checks, %d failed\n", checks, failed);
  return failed != 0;
}
