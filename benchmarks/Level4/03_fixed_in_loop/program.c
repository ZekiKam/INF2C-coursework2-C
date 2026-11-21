#include <stdint.h>

uint32_t balance = 100;
uint32_t history = 0;
uint32_t days = 0;

int main(void)
{
    for (uint32_t day = 0; day < 6; day++) {
        if (day == 3) {
            /* A deposit arrives at the start of day 3 only. */
            // @interrupt external deposit_entry
        }
        balance = balance - 7;
        history = history * 10 + balance % 10;
        days++;
    }
    return 0;
}
