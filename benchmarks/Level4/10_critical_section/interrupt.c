#include <stdint.h>

extern uint32_t tickets;

// @entry refund_entry
// @call refund
// @return eret

void refund(void)
{
    tickets = tickets + 1000;
}
