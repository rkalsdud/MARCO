#ifndef ADC_SCALE_H
#define ADC_SCALE_H

// Conversions of a 12-bit ADC result. Results above 4095 count as 4095.
// No register access: tests/test_adc_scale.c runs every input on a PC.

#include <stdint.h>
#include "actuator.h"

#define ADC_MAX 4095

// Target speed in pulses/s, 0 to MAX_TARGET_PULSES. Used by phase3.
// Keeps the division: it runs once per command, so the few cycles that a
// multiply and shift would save do not matter next to the 100 ms control period.
static inline uint16_t ADC_ToTargetSpeed(uint16_t adcValue){
  if (adcValue > ADC_MAX) adcValue = ADC_MAX;
  return (uint16_t)((uint32_t)adcValue * MAX_TARGET_PULSES / ADC_MAX);
}

// Duty, 0 to MAX_DUTY. Reference for ADC_ToDuty_Quantized (phase2 only).
static inline uint16_t ADC_ToDuty(uint16_t adcValue){
  if (adcValue > ADC_MAX) adcValue = ADC_MAX;
  return (uint16_t)((uint32_t)adcValue * MAX_DUTY / ADC_MAX);
}

// 65536 * 999 / 4095 = 15987.9. The factor was 15984 (divided by 4096) until
// 2026-12-29, which gave 998 for the input 4095.
#define DUTY_SCALE_Q16 15988U

// Same as ADC_ToDuty with a multiply and a shift (phase2 only): equal for 4087
// of the 4096 inputs, 1 higher for the other 9. 4095 * 15988 fits in 32 bits.
static inline uint16_t ADC_ToDuty_Quantized(uint16_t adcValue){
  if (adcValue > ADC_MAX) adcValue = ADC_MAX;
  uint16_t duty = (uint16_t)(((uint32_t)adcValue * DUTY_SCALE_Q16) >> 16);
  if (duty > MAX_DUTY) duty = MAX_DUTY; // not reached with this factor; guards a future change
  return duty;
}

#endif
