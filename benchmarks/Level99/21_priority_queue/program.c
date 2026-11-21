#include <stdint.h>

/* Race: a binary heap of up to 4096 keys (16 KB): sifting jumps between a
 * node and its parent or children, so accesses spread out as the heap grows. */
#define CAPACITY 4096
#define FILL 1500
#define MIXED 800

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t heap[CAPACITY];
uint32_t size;
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static void push(uint32_t key)
{
    uint32_t i = size++;
    while (i > 0 && heap[(i - 1) / 2] > key) {
        heap[i] = heap[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    heap[i] = key;
}

static uint32_t pop(void)
{
    uint32_t top = heap[0], last = heap[--size], i = 0;
    for (;;) {
        uint32_t child = 2 * i + 1;
        if (child >= size) break;
        if (child + 1 < size && heap[child + 1] < heap[child]) child++;
        if (heap[child] >= last) break;
        heap[i] = heap[child];
        i = child;
    }
    heap[i] = last;
    return top;
}

int main(void)
{
    state = seed | 1;
    for (uint32_t i = 0; i < FILL; i++) push(next_random());
    uint32_t mix = 0;
    for (uint32_t i = 0; i < MIXED; i++) {
        uint32_t smallest = pop();
        mix = mix * 3 + (smallest >> 16);
        push(smallest + (next_random() >> 2));
    }
    uint32_t previous = 0, ordered = 1, sum = 0;
    while (size > 0) {
        uint32_t key = pop();
        if (key < previous) ordered = 0;
        previous = key;
        sum += key >> 8;
    }
    result[0] = mix;
    result[1] = sum;
    result[2] = previous;
    result[3] = ordered;
    return 0;
}
