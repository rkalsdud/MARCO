// Runs the phase1 measurement and step-test sequences against a motor model on a PC.
// The output has the same format as the board log, but every number is calculated, not measured.
// Usage: sim_phase1 measure|step|timing
#include <stdarg.h>
#include <string.h>
#include "main.h"
#undef printf
#include "phase1_test.h"

FakeTimer fakeTim7;
FakeRcc fakeRcc;
uint32_t SystemCoreClock = 84000000u;

static double seconds = 0, lastTick = 0, speed = 0, position = 65000;
static int duty = 0, standby = 1, irqMasked = 0, irqPending = 0;

static double steadySpeed(double d){
  static const double c[][2] = {{0,0},{120,0},{140,18.5},{160,28.2},{180,37.2},{200,45.5},{220,53.5},{240,61.2},{260,69.2},{280,78},{330,99},{500,172.8},{800,315},{999,413}};
  for (unsigned i = 1; i < sizeof c / sizeof c[0]; i++)
    if (d <= c[i][0]) return c[i-1][1] + (c[i][1] - c[i-1][1]) * (d - c[i-1][0]) / (c[i][0] - c[i-1][0]);
  return 413;
}

static void advance(double dt){
  double goal = standby ? 0 : steadySpeed(duty);
  speed += (goal - speed) * dt / (goal > speed ? 0.060 : 0.050);
  position += speed * dt;
  seconds += dt;
  if (fakeTim7.CR1 & 1u){
    if (seconds - lastTick >= 0.1){ lastTick += 0.1; irqPending = 1; }
    fakeTim7.CNT = (uint32_t)((seconds - lastTick) * 1e5);
    if (irqPending && !irqMasked){ irqPending = 0; TIM7_IRQHandler(); }
  } else lastTick = seconds;
}

void fakeIrqMask(int masked){ irqMasked = masked; }
uint32_t DWT_GetCycles(void){ advance(10e-6); return (uint32_t)(uint64_t)(seconds * 84e6); }
uint16_t Encoder_GetPulseCount(void){ return (uint16_t)(uint32_t)position; }
void Motor_SetSpeed_Bare(uint16_t d){ duty = d > 999 ? 999 : d; }
void Motor_Forward_Bare(void){ standby = 0; }
void Motor_Stop_Bare(void){ standby = 1; }

int simPrintf(const char *format, ...){
  va_list args;
  va_start(args, format);
  int length = vprintf(format, args);
  va_end(args);
  for (int i = 0; i < length * 9; i++) advance(10 / 115200.0 / 9); // 10 bits per character
  return length;
}

int main(int argc, char **argv){
  if (argc > 1 && strcmp(argv[1], "step") == 0) Phase1_StepTest();
  else if (argc > 1 && strcmp(argv[1], "timing") == 0) Phase1_TimingTest();
  else Phase1_Measure();
  fprintf(stderr, "simulated time %.0f s, motor %s\n", seconds, standby ? "off" : "ON");
  return 0;
}
