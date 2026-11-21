#include <stdint.h>

// @entry meter_entry
// @call meter
// @return eret

void meter(void)
{
    /* Division and remainder by constants overwrite HI and LO. */
    volatile uint32_t t = 123456789;
    t = (t * 7u) / 13u + t % 11u;
}
