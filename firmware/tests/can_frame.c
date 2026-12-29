// Prints the MotorCommand and MotorStatus bytes of the firmware for tests/test_dbc.py, and what the firmware reads back.
#include <stdio.h>
#include "actuator.h"
#include "can_messages.h"

int main(void){
  for (int direction = 0; direction <= DIR_REVERSE; direction++)
    for (int target = 0; target <= MAX_TARGET_PULSES; target++){
      uint32_t data = MotorCommand_Pack(direction, target);
      printf("C %d %d %02x%02x%02x %d %d\n", direction, target, (unsigned)(data & 0xFF), (unsigned)(data >> 8 & 0xFF),
             (unsigned)(data >> 16 & 0xFF), MotorCommand_Direction(data), MotorCommand_TargetSpeed(data));
    }
  for (int direction = 0; direction <= DIR_REVERSE; direction++)
    for (int speed = 0; speed <= 500; speed++)
      for (int error = 0; error <= 1; error++){
        uint32_t data = MotorStatus_Pack(direction, speed, error);
        printf("S %d %d %d %02x%02x%02x%02x %d %d %d\n", direction, speed, error, (unsigned)(data & 0xFF),
               (unsigned)(data >> 8 & 0xFF), (unsigned)(data >> 16 & 0xFF), (unsigned)(data >> 24),
               MotorStatus_Direction(data), MotorStatus_Speed(data), MotorStatus_ErrorFlag(data));
      }
  return MotorStatus_Speed(MotorStatus_Pack(1, 70000, 0)) != 0xFFFF || MotorStatus_ErrorFlag(MotorStatus_Pack(1, 70000, 0)) != 0;
}
