unsigned int values[3] = {0, 0, 0};

int main(void)
{
    unsigned int flags = 90;
    unsigned int mask = 60;
    unsigned int selected = flags & mask;
    unsigned int low_bits = selected & 15;
    values[0] = selected;
    values[1] = low_bits;
    values[2] = low_bits | 128;
    return 0;
}
