unsigned int values[3] = {0, 0, 0};

int main(void)
{
    unsigned int pattern = 0x12345678;
    unsigned int inverted = ~pattern;
    unsigned int low_bits = inverted & 255;
    values[0] = inverted;
    values[1] = low_bits;
    values[2] = inverted ^ pattern;
    return 0;
}
