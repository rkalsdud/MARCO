#include <string.h>
#include "main.h"
#include "control_tick.h"
#include "motor_control.h"

static volatile uint8_t commandDirection = DIR_STOP;
static volatile uint16_t commandTarget = 0;
static volatile uint32_t commandTimeMs = 0;

void Actuator_SetTarget(uint8_t direction, uint16_t targetSpeed, uint32_t nowMs){
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  commandDirection = direction;
  commandTarget = targetSpeed;
  commandTimeMs = nowMs;
  __set_PRIMASK(primask);
}

typedef struct { uint16_t count; uint32_t timeUs; } SavedCount;

uint8_t MotorControl_Run(MotorReport *report){
  static ActuatorState state;
  static SavedCount older, old; // two samples ago and one sample ago
  static uint32_t period = 0, lastMissed = 0;
  static uint8_t started = 0;

  ControlSample sample;
  if (!ControlTick_Take(&sample)) return 0;
  uint32_t periods = 1u + (sample.missed - lastMissed); // more than 1 when the main loop was late
  lastMissed = sample.missed;

  // Real time of the saved count: the interrupt may run late behind another one.
  uint32_t now = period + periods;
  SavedCount saved = { sample.count, now * CONTROL_PERIOD_MS * 1000u + (uint32_t)sample.saveTime * CONTROL_TICK_US };
  if (!started){
    started = 1;
    older = old = saved;
    period = now;
    return 0;
  }

  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  uint8_t direction = commandDirection;
  uint16_t target = commandTarget;
  __set_PRIMASK(primask);

  int32_t measured = Pulse_Rate(saved.count, older.count, saved.timeUs - older.timeUs);
  ActuatorOutput output = Actuator_Step(&state, &actuatorConfig, direction, target, measured,
                                        (float)periods * (CONTROL_PERIOD_MS / 1000.0f));
  Motor_SetSpeed_Bare(output.duty);
  if (output.direction == DIR_FORWARD) Motor_Forward_Bare();
  else if (output.direction == DIR_REVERSE) Motor_Backward_Bare();
  else Motor_Stop_Bare();
  uint16_t pwmTime = ControlTick_Now();

  static uint32_t first = 0;
  if (first == 0) first = now;
  report->period = now - first;
  report->direction = output.direction;
  report->target = output.target;
  report->measured = measured;
  report->duty = output.duty;
  report->saveUs = (uint32_t)sample.saveTime * CONTROL_TICK_US;
  report->pwmUs = (uint32_t)(uint16_t)(pwmTime - sample.saveTime) * CONTROL_TICK_US;
  report->missed = sample.missed;

  period = now;
  older = old;
  old = saved;
  return 1;
}

void MotorControl_PrintHeader(void){
  uint32_t kp, ki; // printed as float bits, to repeat the calculation on a PC (tests/replay_step.c)
  memcpy(&kp, &actuatorConfig.pi.kp, sizeof kp);
  memcpy(&ki, &actuatorConfig.pi.ki, sizeof ki);
  printf("PI,kp=%08lx,ki=%08lx,max=%d,min=%ld\r\n", kp, ki, MAX_DUTY, (long)actuatorConfig.pi.minTarget);
  printf("period,target,measured,duty,save_us,pwm_us,missed\r\n");
}

void MotorControl_Print(const MotorReport *report){
  printf("%lu,%u,%ld,%u,%lu,%lu,%lu\r\n", report->period, report->target, (long)report->measured,
         report->duty, report->saveUs, report->pwmUs, report->missed);
}
