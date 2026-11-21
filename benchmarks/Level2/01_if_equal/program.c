volatile int values[3] = {7, 7, 0};

int main(void)
{
    if (values[0] == values[1]) {
        values[2] = 11;
    }
    return 0;
}
