#include <stdint.h>

extern uint32_t visits;

// @entry visit_entry
// @call record_visit
// @return eret

void record_visit(void)
{
    visits = visits + 1;
}
