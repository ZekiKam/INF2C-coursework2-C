volatile int values[3] = {0, 0, 0};

int main(void)
{
    int count = 5;
    while (count > 0) {
        values[2] = count;
        count--;
    }
    return 0;
}
