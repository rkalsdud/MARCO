#include "actuator.h"
#include "command_sequence.h"

typedef struct { uint8_t direction; uint16_t targetSpeed; uint8_t seconds; } Section;
static const Section steps[] = {{DIR_FORWARD,0,5},{DIR_FORWARD,100,10},{DIR_FORWARD,0,5},{DIR_FORWARD,320,10},{DIR_FORWARD,100,10}};
static const Section ending[] = {{DIR_STOP,320,5},{DIR_FORWARD,320,10},{DIR_STOP,0,5}, // the stop must win over its target
                                 {DIR_REVERSE,100,10},{DIR_STOP,0,5},{DIR_REVERSE,320,10},{DIR_STOP,0,5}};

uint8_t CommandSequence_Get(uint32_t second, uint8_t *direction, uint16_t *targetSpeed){
  const Section *section = steps;
  if (second >= 120){ section = ending; second -= 120; }
  else second %= 40;
  uint32_t count = section == steps ? sizeof steps / sizeof steps[0] : sizeof ending / sizeof ending[0];
  for (uint32_t i = 0; i < count; i++){
    if (second < section[i].seconds){
      *direction = section[i].direction;
      *targetSpeed = section[i].targetSpeed;
      return 1;
    }
    second -= section[i].seconds;
  }
  return 0;
}
