#include <string.h>
#include "main.h"
#include "control_tick.h"
#include "phase1_test.h"
#include "speed_pi.h"

#define MAX_DUTY 999

static void waitMs(uint32_t start, uint32_t ms){ // ms after start (DWT cycles), up to 51 s
  uint32_t cycles = ms * (SystemCoreClock / 1000u);
  while (DWT_GetCycles() - start < cycles) {}
}

static void holdMs(uint32_t ms){
  waitMs(DWT_GetCycles(), ms);
}

// Pulses during the last 2 s of a 3 s run at a fixed duty.
static void measureSpeed(const char *label, uint16_t duty){
  uint32_t start = DWT_GetCycles();
  Motor_SetSpeed_Bare(duty);
  waitMs(start, 1000);
  uint16_t before = Encoder_GetPulseCount();
  waitMs(start, 3000);
  uint16_t pulses = (uint16_t)(Encoder_GetPulseCount() - before);
  printf("%s,%u,%u\r\n", label, duty, pulses);
}

#define TAU_SAMPLES 400
#define TAU_STEP_MS 5

// Changes the duty and stores the pulse count every 5 ms for 2 s, then prints it.
static void measureTau(int round, uint16_t from, uint16_t to){
  static uint16_t pulses[TAU_SAMPLES];
  uint16_t base = Encoder_GetPulseCount();
  uint32_t start = DWT_GetCycles();
  Motor_SetSpeed_Bare(to);
  for (uint32_t i = 0; i < TAU_SAMPLES; i++){
    waitMs(start, (i + 1) * TAU_STEP_MS);
    pulses[i] = (uint16_t)(Encoder_GetPulseCount() - base);
  }
  printf("TAU,%d,%u,%u\r\n", round, from, to);
  for (uint32_t i = 0; i < TAU_SAMPLES; i++)
    printf("%u%s", pulses[i], (i % 20 == 19) ? "\r\n" : " ");
}

static void motorOn(void){
  Motor_SetSpeed_Bare(0);
  Motor_Forward_Bare();
}

static void motorOff(void){
  Motor_SetSpeed_Bare(0);
  Motor_Stop_Bare();
}

void Phase1_Measure(void){
  static const uint16_t duties[] = {100,120,140,160,180,200,220,240,260,280,330,500,800,999};
  const int n = sizeof duties / sizeof duties[0];

  printf("\r\nMEASURE START\r\n");
  motorOn();
  holdMs(3000);
  measureSpeed("MAX_BEFORE", MAX_DUTY);

  for (int round = 1; round <= 3; round++){
    Motor_SetSpeed_Bare(0);
    holdMs(3000);
    measureTau(round, 0, 800);
    measureTau(round, 800, 330);
    measureTau(round, 330, 0);
  }

  holdMs(1000);
  for (int i = 0; i < n; i++) measureSpeed("UP", duties[i]);
  for (int i = n - 1; i >= 0; i--) measureSpeed("DOWN", duties[i]);

  measureSpeed("MAX_AFTER", MAX_DUTY);
  motorOff();
  printf("MEASURE END\r\n");
}

// kp = tau / (K * lambda), ki = 1 / (K * lambda).
// Measured without load on 2026-12-29 by Phase1_Measure(): tau 0.060 s (0 -> 800, median of 3),
// K 0.466 pulse/s per duty (280 to 999). lambda 1.0 s is a choice, slower than needed for margin.
static const PiConfig config = {
  .kp = 0.060f / (0.466f * 1.0f),
  .ki = 1.0f / (0.466f * 1.0f),
  .outMax = MAX_DUTY,
  .minTarget = 30,
};

typedef struct { int32_t target; uint16_t periods; } Section;
static const Section sections[] = {{0,50},{100,100},{0,50},{320,100},{100,100}};

static uint32_t floatBits(float value){
  uint32_t bits;
  memcpy(&bits, &value, sizeof bits);
  return bits;
}

static void takeSample(ControlSample *sample){
  while (!ControlTick_Take(sample)) (void)DWT_GetCycles();
}

void Phase1_StepTest(void){
  PiState state = {0};
  ControlSample sample;
  uint32_t period = 0;

  printf("\r\nSTEP START\r\n");
  printf("PI,kp=%08lx,ki=%08lx,max=%d,min=%ld\r\n", floatBits(config.kp), floatBits(config.ki),
         MAX_DUTY, (long)config.minTarget); // gains as float bits, to repeat the calculation on a PC
  motorOn();
  holdMs(3000);
  measureSpeed("MAX_BEFORE", MAX_DUTY);
  Motor_SetSpeed_Bare(0);
  holdMs(3000);

  printf("period,target,measured,duty,save_us,pwm_us,missed\r\n");
  ControlTick_Start();
  takeSample(&sample);
  uint16_t older = sample.count, old = sample.count; // counts 200 ms and 100 ms ago

  for (int round = 0; round < 3; round++)
    for (unsigned s = 0; s < sizeof sections / sizeof sections[0]; s++)
      for (uint16_t i = 0; i < sections[s].periods; i++){
        takeSample(&sample);
        int32_t measured = Pulse_Rate(sample.count, older, 2 * CONTROL_PERIOD_MS);
        uint16_t duty = Pi_Step(&state, &config, sections[s].target, measured, CONTROL_PERIOD_MS / 1000.0f);
        Motor_SetSpeed_Bare(duty);
        CONTROL_PROBE_LOW();
        uint16_t pwmTime = ControlTick_Now();
        older = old;
        old = sample.count;
        printf("%lu,%ld,%ld,%u,%u,%u,%lu\r\n", period++, (long)sections[s].target, (long)measured, duty,
               sample.saveTime * CONTROL_TICK_US, (pwmTime - sample.saveTime) * CONTROL_TICK_US, sample.missed);
      }

  Motor_SetSpeed_Bare(0);
  measureSpeed("MAX_AFTER", MAX_DUTY);
  motorOff();
  printf("STEP END\r\n");
}

static void holdUs(uint32_t us){
  uint32_t start = DWT_GetCycles();
  while (DWT_GetCycles() - start < us * (SystemCoreClock / 1000000u)) {}
}

// Blocks interrupts across the next period boundary, so TIM7_IRQHandler runs late by about us.
static void delayNextSave(uint32_t us){
  const uint16_t nearEnd = CONTROL_PERIOD_MS * 1000 / CONTROL_TICK_US - 10; // 100 us before the boundary
  while (ControlTick_Now() < nearEnd) (void)DWT_GetCycles();
  __disable_irq();
  while (ControlTick_Now() >= nearEnd) (void)DWT_GetCycles();
  holdUs(us);
  __enable_irq();
}

#define PWM_DELAY_US 500
#define SAVE_DELAY_US 300

// Same calculation as the step test for 60 s. Once in 10 periods the PWM write is delayed (P) and once
// the interrupt is delayed (S), so a zero in the other lines (N) can be told from a broken time reading.
void Phase1_TimingTest(void){
  PiState state = {0};
  ControlSample sample;

  motorOff();
  printf("\r\nTIMING START\r\nperiod,kind,save_us,pwm_us,missed\r\n");
  ControlTick_Start();
  takeSample(&sample);
  CONTROL_PROBE_LOW();
  uint16_t older = sample.count, old = sample.count;

  for (uint32_t period = 0; period < 600; period++){
    takeSample(&sample);
    int32_t measured = Pulse_Rate(sample.count, older, 2 * CONTROL_PERIOD_MS);
    uint16_t duty = Pi_Step(&state, &config, 320, measured, CONTROL_PERIOD_MS / 1000.0f);
    if (period % 10 == 3) holdUs(PWM_DELAY_US);
    Motor_SetSpeed_Bare(duty);
    CONTROL_PROBE_LOW();
    uint16_t pwmTime = ControlTick_Now();
    older = old;
    old = sample.count;
    printf("%lu,%c,%u,%u,%lu\r\n", period, period % 10 == 3 ? 'P' : period % 10 == 7 ? 'S' : 'N',
           sample.saveTime * CONTROL_TICK_US, (pwmTime - sample.saveTime) * CONTROL_TICK_US, sample.missed);
    if (period % 10 == 6) delayNextSave(SAVE_DELAY_US);
  }
  motorOff();
  printf("TIMING END\r\n");
}
