int values[3] = {0, 0, 0};

int main(void)
{
    int number = -64;
    int first = number >> 1;
    int second = first >> 2;
    values[0] = first;
    values[1] = second;
    values[2] = second + 10;
    return 0;
}
