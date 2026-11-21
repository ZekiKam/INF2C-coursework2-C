volatile int values[3] = {5, 0, 0};

int main(void)
{
    int count = 0;
    while (count < values[0]) {
        count++;
    }
    values[2] = count;
    return 0;
}
