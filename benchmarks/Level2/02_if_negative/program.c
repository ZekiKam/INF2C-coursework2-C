volatile int values[3] = {-5, 0, 0};

int main(void)
{
    if (values[0] < 0) {
        values[2] = 11;
    }
    return 0;
}
