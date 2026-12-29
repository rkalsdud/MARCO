// Checks of the ADC conversions over every 12-bit input.
#include <stdio.h>
#include "adc_scale.h"

static int failed = 0, checks = 0;
static void check(const char *name, long got, long expected){
  checks++;
  if (got != expected){ failed++; printf("FAIL %s: got %ld, expected %ld\n", name, got, expected); }
}

static uint16_t quantized_before(uint16_t v){ return (uint16_t)(((uint32_t)v * 15984U) >> 16); }

// Counts "division - quantized" over all inputs. count[0..2] is -1, 0, 1; count[3] is anything else.
static void errors(const char *name, uint16_t (*quantized)(uint16_t), long count[4], long *max){
  count[0] = count[1] = count[2] = count[3] = *max = 0;
  for (int v = 0; v <= ADC_MAX; v++){
    int q = quantized((uint16_t)v), diff = (int)ADC_ToDuty((uint16_t)v) - q;
    count[diff >= -1 && diff <= 1 ? diff + 1 : 3]++;
    if (q > *max) *max = q;
  }
  printf("%s: division - quantized: -1 x %ld, 0 x %ld, +1 x %ld, other x %ld, max duty %ld\n",
         name, count[0], count[1], count[2], count[3], *max);
}

int main(void){
  long c[4], max;
  errors("factor 15984 (before)", quantized_before, c, &max);
  check("before: -1", c[0], 0);
  check("before: 0", c[1], 3592);
  check("before: +1", c[2], 504);
  check("before: max", max, 998);

  errors("factor 15988 (now)", ADC_ToDuty_Quantized, c, &max);
  check("now: -1", c[0], 9);
  check("now: 0", c[1], 4087);
  check("now: +1", c[2], 0);
  check("now: max", max, 999);

  check("quantized 0", ADC_ToDuty_Quantized(0), 0);
  check("quantized 4095", ADC_ToDuty_Quantized(4095), 999);
  check("quantized above the range", ADC_ToDuty_Quantized(65535), 999);
  check("duty 0", ADC_ToDuty(0), 0);
  check("duty 4095", ADC_ToDuty(4095), 999);
  check("duty above the range", ADC_ToDuty(65535), 999);

  check("target 0", ADC_ToTargetSpeed(0), 0);
  check("target 4094", ADC_ToTargetSpeed(4094), 319);
  check("target 4095", ADC_ToTargetSpeed(4095), 320);
  check("target above the range", ADC_ToTargetSpeed(65535), 320);
  int steps_back = 0;
  for (int v = 1; v <= ADC_MAX; v++)
    steps_back += ADC_ToTargetSpeed((uint16_t)v) < ADC_ToTargetSpeed((uint16_t)(v - 1));
  check("target never falls", steps_back, 0);

  printf("adc scale: %d checks, %d failed\n", checks, failed);
  return failed != 0;
}
