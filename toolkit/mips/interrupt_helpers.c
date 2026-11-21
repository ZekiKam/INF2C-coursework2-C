/* Internal support linked only into annotated interrupt benchmarks. */
void benchmark_event(unsigned int marker)
{
    *(volatile unsigned int *)0xbfff0008u = marker;
}

void acknowledge_interrupt(unsigned int mask)
{
    *(volatile unsigned int *)0xbfff000cu = mask;
}
