#include <stdint.h>

uint8_t values[4] = {10, 20, 30, 40};
uint32_t result = 0;

int main(void)
{
    int adjusted = values[0] + values[1];
    adjusted = adjusted - 5;
    values[2] = adjusted;
    result = values[2] + values[3];
    return 0;
}
