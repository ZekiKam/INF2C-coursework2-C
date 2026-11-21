#include <stdint.h>

extern uint32_t stamp;

// @entry stamp_entry
// @call set_stamp
// @return eret

void set_stamp(void)
{
    stamp = 7;
}
