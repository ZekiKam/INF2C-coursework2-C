int values[3] = {0, 0, 0};

int main(void)
{
    int count = 0;
    int total = 0;
    while (count < 4) {
        total += 3;
        count++;
    }
    values[2] = total;
    return 0;
}
