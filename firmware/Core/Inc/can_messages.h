#ifndef CAN_MESSAGES_H
#define CAN_MESSAGES_H

// Payload layout of the frames in others/MARCO.dbc. tests/test_dbc.py compares both.
// The word is CAN data bytes 0 to 3, byte 0 in the lowest bits (TDLR / RDLR).

#include <stdint.h>

#define MOTOR_COMMAND_DLC 3

static inline uint32_t MotorCommand_Pack(uint8_t direction, uint16_t targetSpeed){
  return direction | ((uint32_t)targetSpeed << 8);
}
static inline uint8_t MotorCommand_Direction(uint32_t data){ return data & 0xFF; }
static inline uint16_t MotorCommand_TargetSpeed(uint32_t data){ return (data >> 8) & 0xFFFF; }

#define MOTOR_STATUS_DLC 4

// speed is cut to the 16 bits of the field.
static inline uint32_t MotorStatus_Pack(uint8_t direction, uint32_t speed, uint8_t errorFlag){
  if (speed > 0xFFFF) speed = 0xFFFF;
  return direction | (speed << 8) | ((uint32_t)errorFlag << 24);
}
static inline uint8_t MotorStatus_Direction(uint32_t data){ return data & 0xFF; }
static inline uint16_t MotorStatus_Speed(uint32_t data){ return (data >> 8) & 0xFFFF; }
static inline uint8_t MotorStatus_ErrorFlag(uint32_t data){ return data >> 24; }

#endif
