#include "main.h"
#include "control_tick.h"

static volatile ControlSample latest;
static volatile uint8_t pending = 0;

// TIM7 update every 100 ms. APB1 timer clock = 84 MHz.
void ControlTick_Start(void){
  RCC->APB1ENR |= RCC_APB1ENR_TIM7EN;
  (void)RCC->APB1ENR; // let the clock settle before the first register write

#ifdef CONTROL_PROBE
  CONTROL_PROBE_LOW();
  GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODER8) | GPIO_MODER_MODER8_0; // PA8 output
#endif

  TIM7->PSC = 840 - 1;   // 84 MHz / 840 = 100 kHz, 10 us per count
  TIM7->ARR = 10000 - 1; // 100 ms
  TIM7->EGR = TIM_EGR_UG; // load PSC now
  TIM7->SR = 0;           // drop the update flag set by UG
  TIM7->DIER = TIM_DIER_UIE;

  pending = 0;
  latest.missed = 0;
  NVIC_ClearPendingIRQ(TIM7_IRQn);
  NVIC_EnableIRQ(TIM7_IRQn);
  TIM7->CR1 = TIM_CR1_CEN;
}

// Only stores the count. The control calculation runs in the main loop.
void TIM7_IRQHandler(void){
  latest.saveTime = (uint16_t)TIM7->CNT;
  latest.count = Encoder_GetPulseCount();
  CONTROL_PROBE_HIGH();
  TIM7->SR = ~TIM_SR_UIF;
  if (pending) latest.missed++;
  pending = 1;
}

uint8_t ControlTick_Take(ControlSample *sample){
  if (!pending) return 0;
  NVIC_DisableIRQ(TIM7_IRQn);
  __DSB();
  __ISB();
  sample->count = latest.count;
  sample->saveTime = latest.saveTime;
  sample->missed = latest.missed;
  pending = 0;
  NVIC_EnableIRQ(TIM7_IRQn);
  return 1;
}

uint16_t ControlTick_Now(void){
  return (uint16_t)TIM7->CNT;
}
