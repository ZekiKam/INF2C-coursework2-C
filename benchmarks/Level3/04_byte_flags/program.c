#include <stdint.h>

uint8_t flags[4] = {90, 0, 0, 0};
uint32_t result = 0;

int main(void)
{
    flags[1] = flags[0] & 15;
    flags[2] = flags[1] | 128;
    flags[3] = flags[2] ^ 2;
    result = flags[3];
    return 0;
}
