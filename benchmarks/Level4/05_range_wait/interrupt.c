#include <stdint.h>

extern volatile uint32_t ready;

// @entry sensor_entry
// @call sensor
// @return eret

void sensor(void)
{
    ready = 21;
}
