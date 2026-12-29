// Stand-in for Core/Inc/main.h so that control_tick.c and phase1_test.c run on a PC.
// Time moves only inside DWT_GetCycles() and simPrintf() (see sim_phase1.c).
#ifndef FAKE_MAIN_H
#define FAKE_MAIN_H
#include <stdint.h>
#include <stdio.h>
#include "actuator.h"

typedef struct { volatile uint32_t PSC, ARR, EGR, SR, DIER, CR1, CNT; } FakeTimer;
typedef struct { volatile uint32_t APB1ENR; } FakeRcc;
extern FakeTimer fakeTim7;
extern FakeRcc fakeRcc;
#define TIM7 (&fakeTim7)
#define RCC (&fakeRcc)
#define RCC_APB1ENR_TIM7EN (1u << 5)
#define TIM_EGR_UG 1u
#define TIM_DIER_UIE 1u
#define TIM_CR1_CEN 1u
#define TIM_SR_UIF 1u
#define TIM7_IRQn 55
#define NVIC_EnableIRQ(n) (void)(n)
#define NVIC_DisableIRQ(n) (void)(n)
#define NVIC_ClearPendingIRQ(n) (void)(n)
void fakeIrqMask(int masked);
#define __disable_irq() fakeIrqMask(1)
#define __enable_irq() fakeIrqMask(0)
int fakeIrqMasked(void);
#define __get_PRIMASK() ((uint32_t)fakeIrqMasked())
#define __set_PRIMASK(m) fakeIrqMask((int)(m))
#define __DSB()
#define __ISB()

extern uint32_t SystemCoreClock;
uint32_t DWT_GetCycles(void);
uint16_t Encoder_GetPulseCount(void);
void Motor_SetSpeed_Bare(uint16_t duty);
void Motor_Forward_Bare(void);
void Motor_Backward_Bare(void);
void Motor_Stop_Bare(void);
void TIM7_IRQHandler(void);
int simPrintf(const char *format, ...);
#define printf simPrintf
#endif
