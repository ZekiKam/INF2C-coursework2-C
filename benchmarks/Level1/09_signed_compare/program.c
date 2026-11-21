int values[3] = {0, 0, 0};

int main(void)
{
    int first = -7;
    int second = 3;
    int is_less = first < second;
    int distance = second - first;
    values[0] = is_less;
    values[1] = distance;
    values[2] = distance < 20;
    return 0;
}
