unsigned int values[3] = {0, 0, 0};

int main(void)
{
    unsigned int message = 90;
    unsigned int key = 60;
    unsigned int encoded = message ^ key;
    unsigned int decoded = encoded ^ key;
    values[0] = encoded;
    values[1] = decoded;
    values[2] = encoded ^ 15;
    return 0;
}
