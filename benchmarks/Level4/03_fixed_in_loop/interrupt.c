#include <stdint.h>

extern uint32_t balance;

// @entry deposit_entry
// @call deposit
// @return eret

void deposit(void)
{
    balance = balance + 50;
}
