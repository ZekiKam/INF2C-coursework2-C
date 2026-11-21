#ifndef COURSEWORK_H
#define COURSEWORK_H

#include <stdbool.h>
#include <stdint.h>

/* Clock. Time moves only when you call next_cycle(): one call = one cycle.
 * It returns this cycle's interrupt signal: the external interrupt requests
 * in bits 0..4. Handle it every cycle, whatever state the CPU is in. */
uint32_t next_cycle(void);

/* Memory is slow and split into two steps: request, then acknowledge.
 *
 *     if (request_mem_read(pc) && ack_mem_read(pc, &instruction)) ...
 *
 * request_mem_read/request_mem_write return true once memory has the
 * request. Asking again for a request that is already in flight simply
 * returns true, so the line above can run every cycle. They return false
 * when memory cannot take a new request this cycle (try again next cycle):
 * memory accepts at most one new request per cycle, keeps at most
 * MEM_MAX_IN_FLIGHT requests in flight, and a different write to an address
 * must wait until the earlier write there has been acknowledged.
 * A request accepted in cycle t completes in cycle t + MEM_LATENCY.
 *
 * ack_mem_read/ack_mem_write return false until the request has completed.
 * On true, the request is finished; ack_mem_read also stores the word in
 * *value (it leaves *value unchanged on false).
 *
 * Levels 0-4 need only the one-line pattern above. Level99 only (optional):
 * several requests may be in flight at once, so a faster design can request
 * what it will need early and acknowledge each one when it needs it.
 *
 * Reads are whole aligned words. Writes have size 1, 2 or 4 and must be
 * aligned to their size.
 *
 * Device addresses (0x?FFF0000 to 0x?FFF000C) are not memory: a store to a
 * device must be acknowledged before the CPU continues (no other request may
 * be sent meanwhile), and device reads must not be cached. */
#define MEM_LATENCY 50u
#define MEM_MAX_IN_FLIGHT 16u
bool request_mem_read(uint32_t address);
bool ack_mem_read(uint32_t address, uint32_t *value);
bool request_mem_write(uint32_t address, uint32_t value, uint32_t size);
bool ack_mem_write(uint32_t address);

/* True once the program has written its completion flag. */
uint32_t simulation_finished(void);
void simulation_error(uint32_t pc, uint32_t instruction, uint32_t reason);
void not_implemented(void);

#define SIM_UNSUPPORTED_INSTRUCTION 1u
#define SIM_UNSUPPORTED_INTERRUPT 2u
#define SIM_INVALID_DELAY_SLOT 3u
#define SIM_CYCLE_OVERFLOW 4u
#define SIM_INVALID_MEMORY_ACCESS 5u
#define SIM_ARITHMETIC_ERROR 6u

/* Implemented by the student. */
void simulate(void);

/* Used only by the supplied main.c. */
void prepare_benchmark(int argc, char **argv);
void load_memory(void);
void load_interrupts(void);
uint32_t run_simulator(void);
void save_memory(void);

#endif
