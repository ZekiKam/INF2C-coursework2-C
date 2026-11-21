#include <stdint.h>

uint32_t high = 0;
uint32_t low = 0;
uint32_t mixed = 0;

int main(void)
{
    uint32_t a = 1200003, b = 950001, w = 0;
    /* MULTU leaves its 64-bit result in HI and LO. Here it is read back
     * only after the whole interrupt range, and the handler divides,
     * which also uses HI and LO: the interrupt entry saves and restores
     * them, so they must survive exactly. (The loop avoids MUL, which
     * leaves HI and LO unpredictable.) */
    __asm__ volatile("multu %0, %1" : : "r"(a), "r"(b));
    // @interrupt external meter_entry
    for (uint32_t i = 0; i < 16; i++) {
        w = (w << 1) ^ (w >> 3) ^ i;
    }
    // @interrupt end
    __asm__ volatile("mfhi %0" : "=r"(high));
    __asm__ volatile("mflo %0" : "=r"(low));
    mixed = w;
    return 0;
}
