#ifndef PHASE1_TEST_H
#define PHASE1_TEST_H

// All return when finished, with the motor stopped.
void Phase1_MaxSpeed(const char *label); // 3 s at the maximum duty
void Phase1_Measure(void);  // open loop: maximum speed, time constant, duty-speed curve
void Phase1_StepTest(void); // closed loop: target steps, three rounds
void Phase1_TimingTest(void); // period and delays, with known delays added; the motor stays off

#endif
