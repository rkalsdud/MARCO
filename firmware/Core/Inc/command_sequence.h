#ifndef COMMAND_SEQUENCE_H
#define COMMAND_SEQUENCE_H

#include <stdint.h>

// Fixed MotorCommand content for the closed-loop test over CAN, one step per second from 0.
// The first 120 s are the Phase1_StepTest() steps, then stop, restart, stop,
// and reverse at 100 and 320 with a stop after each.
// Every section starts at a multiple of 5 s, so no change falls on a ControlHeartbeat slot.
// Returns 0 after the end.
uint8_t CommandSequence_Get(uint32_t second, uint8_t *direction, uint16_t *targetSpeed);

#endif
