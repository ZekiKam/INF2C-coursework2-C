#include <stdint.h>

volatile uint32_t ready = 0;
uint32_t answer = 0;
uint32_t checksum = 0;

int main(void)
{
    uint32_t sum = 0;
    /* The sensor interrupt arrives while this loop runs, or at the
     * latest when it ends. */
    // @interrupt external sensor_entry
    for (uint32_t i = 0; i < 10; i++) {
        sum += (i + 1) * 3;
    }
    // @interrupt end
    while (!ready) {
        /* wait for the sensor */
    }
    answer = ready * 2;
    checksum = sum + answer;
    return 0;
}
