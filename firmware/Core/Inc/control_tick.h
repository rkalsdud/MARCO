#ifndef CONTROL_TICK_H
#define CONTROL_TICK_H

#include <stdint.h>

#define CONTROL_PERIOD_MS 100
#define CONTROL_TICK_US 10 // resolution of TIM7->CNT

// Uncomment to watch the timing on PA8 with a logic analyzer: high from the saved count to the PWM write.
//#define CONTROL_PROBE
#ifdef CONTROL_PROBE
#define CONTROL_PROBE_HIGH() (GPIOA->BSRR = GPIO_BSRR_BS8)
#define CONTROL_PROBE_LOW() (GPIOA->BSRR = GPIO_BSRR_BR8)
#else
#define CONTROL_PROBE_HIGH() ((void)0)
#define CONTROL_PROBE_LOW() ((void)0)
#endif

typedef struct {
  uint16_t count;    // encoder count saved in the interrupt
  uint16_t saveTime; // TIM7->CNT when it was saved, i.e. the delay after the period boundary
  uint32_t missed;   // periods that arrived before the previous one was taken
} ControlSample;

void ControlTick_Start(void);
uint8_t ControlTick_Take(ControlSample *sample); // 1 when a new period has started
uint16_t ControlTick_Now(void);                  // TIM7->CNT, time since the period boundary

#endif
