volatile int values[3] = {4, 3, 0};

int main(void)
{
    int total = 0;
    for (int i = 0; i < values[0]; i++) {
        total += values[1];
    }
    values[2] = total;
    return 0;
}
