#include <stdint.h>

int8_t values[4] = {-12, 5, -3, 8};
int32_t result = 0;

int main(void)
{
    int value = values[0];
    if (value < 0) {
        values[0] = 0;
    }
    result = values[0] + values[1];
    return 0;
}
