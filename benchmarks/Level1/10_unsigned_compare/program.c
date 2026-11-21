unsigned int values[3] = {0, 0, 0};

int main(void)
{
    unsigned int first = 0xffffffff;
    unsigned int second = 3;
    unsigned int is_less = first < second;
    unsigned int difference = first - second;
    values[0] = is_less;
    values[1] = difference;
    values[2] = difference > second;
    return 0;
}
