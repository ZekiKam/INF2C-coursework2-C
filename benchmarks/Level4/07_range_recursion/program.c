#include <stdint.h>

uint32_t paths = 0;
uint32_t stamp = 0;
uint32_t answer = 0;

/* Monotone lattice paths through a grid, by plain recursion. */
static uint32_t count_paths(uint32_t right, uint32_t down)
{
    if (right == 0 || down == 0) return 1;
    return count_paths(right - 1, down) + count_paths(right, down - 1);
}

int main(void)
{
    /* The interrupt may arrive deep inside the recursion: return
     * addresses and stack frames must all survive. */
    // @interrupt external stamp_entry
    paths = count_paths(4, 4);
    // @interrupt end
    answer = paths * 10 + stamp;
    return 0;
}
