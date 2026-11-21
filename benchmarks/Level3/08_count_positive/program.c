#include <stdint.h>

int8_t values[4] = {-5, 10, -2, 30};
int32_t results[2] = {0, 0};

int main(void)
{
    int count = 0;
    int total = 0;
    for (int i = 0; i < 4; i++) {
        if (values[i] > 0) {
            count++;
            total += values[i];
        }
    }
    results[0] = count;
    results[1] = total;
    return 0;
}
