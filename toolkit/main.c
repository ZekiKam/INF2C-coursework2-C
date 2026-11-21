#include "coursework.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    prepare_benchmark(argc, argv);

    load_memory();       /* mem_in.hex */
    load_interrupts();   /* generated interrupt events */

    uint32_t cycles = run_simulator();   /* counted by next_cycle() calls */

    printf("Simulation finished.\nCycles: %u\n", cycles);
    save_memory();
    return 0;
}
