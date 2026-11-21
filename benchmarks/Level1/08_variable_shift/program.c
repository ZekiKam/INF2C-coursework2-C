unsigned int values[3] = {0, 0, 0};

int main(void)
{
    unsigned int number = 7;
    unsigned int shift = 3;
    unsigned int first = number << shift;
    shift = shift + 1;
    unsigned int second = first << shift;
    values[0] = first;
    values[1] = second;
    values[2] = second >> shift;
    return 0;
}
