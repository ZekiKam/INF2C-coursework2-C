int values[3] = {0, 0, 0}; //{33, 36, 31}

int main(void)
{
    int price = 40;
    int discount = 7;
    int delivery = 3;
    int subtotal = price - discount;
    int total = subtotal + delivery;
    values[0] = subtotal;
    values[1] = total;
    values[2] = total - 5;
    return 0;
}
