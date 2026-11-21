#include <stdint.h>

int16_t values[4] = {-20, 20, 95, 120};
int32_t result = 0;

int main(void)
{
    int total = 0;
    for (int i = 0; i < 4; i++) {
        int adjusted = values[i] + 10;
        if (adjusted < 0) {
            adjusted = 0;
        } else if (adjusted > 100) {
            adjusted = 100;
        }
        values[i] = adjusted;
        total += values[i];
    }
    result = total;
    return 0;
}
