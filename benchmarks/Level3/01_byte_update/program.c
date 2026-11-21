#include <stdint.h>

uint8_t values[4] = {10, 20, 30, 40};
uint32_t result = 0;

int main(void)
{
    values[1] = 15;
    result = values[1];
    return 0;
}
