#include <stdint.h>

/* Race: breadth-first searches over a random graph in CSR form (2048 nodes,
 * 8192 edges): the queue is sequential but neighbours are scattered. */
#define NODES 2048
#define EDGES 8192
#define SEARCHES 2
#define UNSEEN 0xffff

uint32_t seed = 20261006;
uint32_t result[4];
uint16_t first[NODES + 1], target[EDGES];
uint16_t distance[NODES], queue[NODES];
uint16_t degree[NODES];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int main(void)
{
    state = seed | 1;
    uint32_t base = state;
    /* Two passes over the same random edge list: count, then place. */
    for (uint32_t e = 0; e < EDGES; e++) degree[next_random() & (NODES - 1)]++;
    uint32_t total = 0;
    for (uint32_t n = 0; n < NODES; n++) {
        first[n] = (uint16_t)total;
        total += degree[n];
        degree[n] = 0;
    }
    first[NODES] = (uint16_t)total;
    state = base;
    for (uint32_t e = 0; e < EDGES; e++) {
        uint32_t from = next_random() & (NODES - 1);
        target[first[from] + degree[from]++] = (uint16_t)((from * 31 + e * 7) & (NODES - 1));
    }
    uint32_t reached = 0, far = 0, mix = 0;
    for (uint32_t s = 0; s < SEARCHES; s++) {
        for (uint32_t n = 0; n < NODES; n++) distance[n] = UNSEEN;
        uint32_t source = (s * 409) & (NODES - 1), head = 0, tail = 0;
        distance[source] = 0;
        queue[tail++] = (uint16_t)source;
        while (head < tail) {
            uint32_t at = queue[head++];
            for (uint32_t e = first[at]; e < first[at + 1]; e++) {
                uint32_t to = target[e];
                if (distance[to] == UNSEEN) {
                    distance[to] = (uint16_t)(distance[at] + 1);
                    queue[tail++] = (uint16_t)to;
                }
            }
        }
        reached += tail;
        for (uint32_t n = 0; n < NODES; n++)
            if (distance[n] != UNSEEN) {
                if (distance[n] > far) far = distance[n];
                mix = mix * 3 + distance[n];
            }
    }
    result[0] = reached;
    result[1] = far;
    result[2] = mix;
    result[3] = first[NODES / 2];
    return 0;
}
