volatile int values[3] = {7, 3, 0};

int main(void)
{
    if (values[0] != values[1]) {
        values[2] = 11;
    } else {
        values[2] = 22;
    }
    return 0;
}
