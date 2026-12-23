#include "ArmSafety.h"

volatile uint32_t armPulses = 0;
volatile uint32_t armTarget = 0;
volatile bool armReached = false;
ArmSafety arm;
