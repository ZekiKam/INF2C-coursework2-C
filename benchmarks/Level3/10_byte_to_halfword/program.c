#include <stdint.h>

uint8_t input[4] = {1, 20, 100, 250};
uint16_t output[4] = {0, 0, 0, 0};

int main(void)
{
    for (int i = 0; i < 4; i++) {
        int scaled = input[i] * 2;
        if (scaled > 300) {
            scaled = 300;
        }
        output[i] = scaled;
    }
    return 0;
}
