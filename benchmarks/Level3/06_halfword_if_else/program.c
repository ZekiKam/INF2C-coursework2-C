#include <stdint.h>

uint16_t values[2] = {1200, 900};
uint32_t result = 0;

int main(void)
{
    int value = values[0];
    if (value > 1000) {
        values[0] = 1000;
    } else {
        values[0] = value + 50;
    }
    result = values[0] + values[1];
    return 0;
}
