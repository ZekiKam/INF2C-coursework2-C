volatile int values[3] = {5, 0, 0};

int main(void)
{
    int total = 0;
    for (int i = 1; i <= values[0]; i++) {
        total += i;
    }
    values[2] = total;
    return 0;
}
