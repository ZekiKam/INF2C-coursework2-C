#include <stdint.h>

extern uint8_t status[4];

// @entry status_entry
// @call device_status
// @return eret

void device_status(void)
{
    status[1] = 0xa1;
    status[3] = 0xb3;
}
