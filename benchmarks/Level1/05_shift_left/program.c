unsigned int values[3] = {0, 0, 0};

int main(void)
{
    unsigned int number = 3;
    unsigned int first = number << 2;
    unsigned int second = first << 1;
    values[0] = first;
    values[1] = second;
    values[2] = second + 5;
    return 0;
}
