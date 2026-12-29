// Closed-loop check of Pi_Step on a PC with a motor model (calculated, not measured).
// Motor: open-loop curve of 2026-12-29 (mean of up and down) with first-order lag, separate for speeding up and slowing down.
// Limits are the task 14 pass criteria 1, 2, 3 and 7.
#include <math.h>
#include <stdio.h>
#include "speed_pi.h"

#define TS 0.1
#define DT 0.0005
#define SUBSTEPS 200

typedef struct { double duty, speed; } Point;
static const Point curve[] = {{0,0},{120,0},{140,18.5},{160,28.2},{180,37.2},{200,45.5},{220,53.5},{240,61.2},{260,69.2},{280,78},{330,99},{500,172.8},{800,315},{999,413}};

static double steadySpeed(double duty){
  for (unsigned i = 1; i < sizeof curve / sizeof curve[0]; i++){
    Point a = curve[i-1], b = curve[i];
    if (duty <= b.duty) return a.speed + (b.speed - a.speed) * (duty - a.duty) / (b.duty - a.duty);
  }
  return 413;
}

typedef struct { int32_t target; int seconds; } Section;
static const Section sections[] = {{0,5},{100,10},{0,5},{320,10},{100,10},{0,5}};

static int runCase(double scale, double tauUp, double tauDown, double lambda){
  const double k = 0.466, tauDesign = 0.060; // measured 2026-12-29
  PiConfig config = {(float)(tauDesign / (k * lambda)), (float)(1.0 / (k * lambda)), 999.0f, 30};
  PiState state = {0};
  double speed = 0, position = 65000.0; // starts close to the 16-bit wrap
  uint16_t count[3];
  for (int i = 0; i < 3; i++) count[i] = (uint16_t)position;
  int32_t previousTarget = 0;
  int failures = 0;

  for (unsigned s = 0; s < sizeof sections / sizeof sections[0]; s++){
    int32_t target = sections[s].target;
    int steps = sections[s].seconds * 10;
    int over = 0, lastOutside = -1, lastMoving = -1, dutyInStop = 0;
    double sum = 0;
    for (int n = 0; n < steps; n++){
      count[0] = count[1]; count[1] = count[2]; count[2] = (uint16_t)(uint32_t)position;
      int32_t measured = Pulse_Rate(count[2], count[0], 200000);
      uint16_t duty = Pi_Step(&state, &config, target, measured, (float)TS);
      int beyond = (target >= previousTarget) ? measured - target : target - measured;
      if (beyond > over) over = beyond;
      if (measured - target > 15 || target - measured > 15) lastOutside = n;
      if (measured != 0) lastMoving = n;
      if (target == 0 && duty != 0) dutyInStop = 1;
      if (n >= steps - 50) sum += measured;
      for (int i = 0; i < SUBSTEPS; i++){
        double goal = steadySpeed(duty) * scale;
        if (speed < 1 && duty < 150) goal = 0; // static friction
        speed += (goal - speed) * DT / (goal > speed ? tauUp : tauDown);
        position += speed * DT;
      }
    }
    double meanError = sum / 50 - target;
    int bad = (target == 0) ? (dutyInStop || lastMoving >= 20)
                            : (over > 32 || lastOutside >= 50 || fabs(meanError) > 5);
    if (bad){
      printf("FAIL scale=%.1f tau=%.2f/%.2f lambda=%.1f %ld->%ld: over=%d settle=%.1fs mean error=%.1f duty in stop=%d\n",
             scale, tauUp, tauDown, lambda, (long)previousTarget, (long)target, over, (lastOutside + 1) * TS, meanError, dutyInStop);
      failures++;
    }
    previousTarget = target;
  }
  return failures;
}

int main(void){
  static const double scales[] = {0.9, 1.0, 1.1, 1.6};
  static const double taus[][2] = {{0.06,0.05},{0.03,0.02},{0.15,0.07},{0.3,0.15}};
  int failures = 0, cases = 0;
  for (unsigned i = 0; i < 4; i++)
    for (unsigned j = 0; j < 4; j++){
      failures += runCase(scales[i], taus[j][0], taus[j][1], 1.0);
      cases++;
    }
  printf("closed loop: %d cases, %d failed sections\n", cases, failures);
  return failures != 0;
}
