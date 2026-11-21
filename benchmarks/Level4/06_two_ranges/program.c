#include <stdint.h>

uint32_t visits = 0;
uint32_t total = 0;
uint32_t combined = 0;

int main(void)
{
    uint32_t x = 1;
    /* Morning shift: the first visit arrives somewhere in here. */
    // @interrupt external visit_entry
    for (uint32_t i = 0; i < 8; i++) {
        x = x * 3 + i;
    }
    // @interrupt end
    total = x;
    /* Evening shift: a second, separate visit. */
    // @interrupt external visit_entry
    for (uint32_t i = 0; i < 8; i++) {
        x = x ^ (x << 2) ^ i;
    }
    // @interrupt end
    combined = x + visits;
    return 0;
}
