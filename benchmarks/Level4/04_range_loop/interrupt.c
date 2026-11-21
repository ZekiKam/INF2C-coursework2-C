#include <stdint.h>

extern uint32_t token;

// @entry token_entry
// @call give_token
// @return eret

void give_token(void)
{
    token = 42;
}
