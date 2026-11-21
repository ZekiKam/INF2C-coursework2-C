#include <stdint.h>

uint32_t tickets = 0;
uint32_t sold = 0;
uint32_t audit = 0;

/* Status.IE is bit 0: clear it to hold interrupts back, restore it after.
 * The NOPs keep each CP0 write apart from the instructions around it. */
static uint32_t interrupts_off(void)
{
    uint32_t status;
    __asm__ volatile("mfc0 %0, $12\n\tnop" : "=r"(status));
    __asm__ volatile("nop\n\tnop\n\tmtc0 %0, $12\n\tnop\n\tnop\n\tnop" : : "r"(status & ~1u));
    return status;
}

static void interrupts_restore(uint32_t status)
{
    __asm__ volatile("nop\n\tnop\n\tmtc0 %0, $12\n\tnop\n\tnop\n\tnop" : : "r"(status));
}

int main(void)
{
    // @interrupt external refund_entry
    for (uint32_t i = 0; i < 10; i++) {
        /* The handler also changes tickets: keep this update whole by
         * holding interrupts back until it is finished. */
        uint32_t saved = interrupts_off();
        uint32_t t = tickets;
        t = t + 3;
        sold = sold + 1;
        tickets = t;
        interrupts_restore(saved);
    }
    // @interrupt end
    audit = tickets * 100 + sold;
    return 0;
}
