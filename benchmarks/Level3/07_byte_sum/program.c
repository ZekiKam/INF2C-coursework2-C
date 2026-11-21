#include <stdint.h>

uint8_t values[4] = {1, 255, 128, 127};
uint32_t result = 0;

int main(void)
{
    unsigned int total = 0;
    for (int i = 0; i < 4; i++) {
        total += values[i];
    }
    result = total;
    return 0;
}
