// Feeds target and measured from a Phase1_StepTest() or phase3 log into Pi_Step and compares the duty of
// every line with the board (pass criterion 8). Usage: replay_step LOG
#include <stdio.h>
#include <string.h>
#include "speed_pi.h"

int main(int argc, char **argv){
  FILE *file = argc > 1 ? fopen(argv[1], "r") : NULL;
  if (!file){ fprintf(stderr, "usage: replay_step LOG\n"); return 2; }
  PiConfig config = {0};
  PiState state = {0};
  char line[256];
  unsigned kpBits, kiBits, period, lines = 0, different = 0, gaps = 0;
  int max, target, measured, duty, minTarget, ready = 0;
  while (fgets(line, sizeof line, file)){
    if (sscanf(line, "PI,kp=%x,ki=%x,max=%d,min=%d", &kpBits, &kiBits, &max, &minTarget) == 4){
      memcpy(&config.kp, &kpBits, 4);
      memcpy(&config.ki, &kiBits, 4);
      config.outMax = (float)max;
      config.minTarget = minTarget;
      ready = 1;
      printf("kp %.5f, ki %.5f\n", (double)config.kp, (double)config.ki);
    } else if (ready && sscanf(line, "%u,%d,%d,%d,", &period, &target, &measured, &duty) == 4){
      if (period != lines) gaps++;
      int expected = Pi_Step(&state, &config, target, measured, 0.1f);
      if (expected != duty && different++ < 5) printf("period %u: board %d, PC %d\n", period, duty, expected);
      lines++;
    }
  }
  printf("%u lines, %u different, %u gaps in the period number\n", lines, different, gaps);
  return !(lines >= 1200 && different == 0 && gaps == 0);
}
