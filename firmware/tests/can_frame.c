// Prints the MotorCommand bytes of the firmware for tests/test_dbc.py, and what the firmware reads back.
#include <stdio.h>
#include "actuator.h"
#include "can_messages.h"

int main(void){
  for (int direction = 0; direction <= DIR_REVERSE; direction++)
    for (int target = 0; target <= MAX_TARGET_PULSES; target++){
      uint32_t data = MotorCommand_Pack(direction, target);
      printf("%d %d %02x%02x%02x %d %d\n", direction, target, (unsigned)(data & 0xFF), (unsigned)(data >> 8 & 0xFF),
             (unsigned)(data >> 16 & 0xFF), MotorCommand_Direction(data), MotorCommand_TargetSpeed(data));
    }
  return 0;
}
