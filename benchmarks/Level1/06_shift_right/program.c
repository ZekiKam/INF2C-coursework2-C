unsigned int values[3] = {0, 0, 0};

int main(void)
{
    unsigned int number = 0x80000040;
    unsigned int first = number >> 4;
    unsigned int second = first >> 2;
    values[0] = first;
    values[1] = second;
    values[2] = second & 255;
    return 0;
}
