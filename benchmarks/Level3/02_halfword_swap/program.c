#include <stdint.h>

uint16_t values[2] = {1000, 2000};
uint32_t results[2] = {0, 0};

int main(void)
{
    uint16_t temporary = values[0];
    values[0] = values[1];
    values[1] = temporary;
    results[0] = values[0];
    results[1] = values[1];
    return 0;
}
