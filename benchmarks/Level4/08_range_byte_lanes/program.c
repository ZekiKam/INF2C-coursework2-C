#include <stdint.h>

/* Four 8-bit status registers packed into one word. Main owns lanes 0
 * and 2; the interrupt handler writes lanes 1 and 3. */
uint8_t status[4] = {0x10, 0x20, 0x30, 0x40};
uint32_t rounds = 0;
uint32_t sum = 0;

int main(void)
{
    // @interrupt external status_entry
    for (uint32_t i = 0; i < 6; i++) {
        status[0] = (uint8_t)(status[0] + 3);
        status[2] = (uint8_t)(status[2] ^ (i << 1));
        rounds++;
    }
    // @interrupt end
    sum = status[0] + status[1] + status[2] + status[3];
    return 0;
}
