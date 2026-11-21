# Simulator guide

Start with the [README](../README.md) for setup, testing and submission.
These notes explain the simulator interface and provide implementation help.
The coursework specification defines the required behaviour and assessment rules.
All paths and commands below are relative to the coursework root folder.

- [Cycles and memory](#how-your-simulator-runs-cycles-and-memory)
- [Your first new instruction](#your-first-new-instruction-step-by-step)
- [When a test fails](#when-a-test-fails)
- [Branches and delay slots](#branches-and-the-delay-slot-level2)
- [Levels, Level99 and area](#what-to-implement)
- [Understanding the files](#understanding-the-files)
- [Building and running directly](#building-and-running-directly)

## How your simulator runs: cycles and memory

Your CPU is a **multicycle state machine**. The top of `simulator.c` lists its
states (IF, ID, EX, MEM, WB) and the variables that keep their values from one
cycle to the next. `simulate()` contains the clock loop; do not change it:

```c
while (!simulation_finished()) {
    uint32_t interrupt_signal = next_cycle();  /* one loop iteration = one cycle */
    state = next_state;                         /* clock edge: enter next_state */
    interrupt(interrupt_signal);                /* every cycle, in any state */
    switch (state) { ... }                      /* this cycle's work; sets next_state */
}
```

**Memory is slow.** Reading or writing takes two steps across many cycles:
send a request, then wait until memory answers.

```c
case STATE_IF:
    if (request_mem_read(pc) && ack_mem_read(pc, &instruction))
        next_state = STATE_ID;  /* the instruction has arrived */
    break;                    /* not yet: stay here and ask again next cycle */
```

`request_mem_read()`/`request_mem_write()` send a request; asking again for
a request that is already on its way just returns `true`, so this one line
can run every cycle. They return `false` only when memory cannot take a new
request this cycle. `ack_mem_read()`/`ack_mem_write()` return `true` once
the request has finished. `STATE_IF` and the `lw`/`sw` cases of
`STATE_MEM` in the starter already work this way; copy the pattern for the
other loads and stores; that is all Levels 0–4 need. (Level99 only,
optional: several requests can be on their way at once, so a faster design
can request what it will need early.)
Stores to device addresses (such as the interrupt markers at `0x?FFF0008`)
must be acknowledged before the CPU continues; the pattern above does that.

You do not need to count cycles: the framework counts them and prints
`Cycles:` after each run. Levels0–4 only check the final memory, so a slow
simulator is fine.

## Your first new instruction, step by step

Every Level works the same way: run a benchmark, see which instruction is
missing, add it, run again. Here is the whole loop for the first Level1
benchmark.

1. Run it:

   ```sh
   make test=level1/01
   ```

   The test stops and tells you what is missing:

   ```text
   Your simulator stopped at PC 0xbfc00138 on instruction `subu` (0x00621023): unsupported instruction.
     Next step: add `subu` to decode() and execute() in simulator.c.
   ```

2. Look up `subu` in the instruction table of the coursework specification:
   its opcode, its `funct` value, and which fields must be zero.

3. In `decode()`, add a `case` for it next to `addu`, which is already there.
   Check the fields that must be zero, then set `decoded_operation`:

   ```c
   case 35: /* subu requires a zero shamt field. */
       if (shamt != 0) return;
       decoded_operation = MIPS_SUBU;
       break;
   ```

4. In `execute()`, add what it does next to `MIPS_ADDU`: compute `result`
   and say which register receives it in `result_register`.

5. Run the test again. It either passes, stops at the next missing
   instruction, or shows which values in memory are wrong (see below).

Most of Levels 1 and 2 is this loop repeated: one instruction at a time,
one benchmark at a time, in numerical order. The `program.s` file in each
benchmark folder shows the assembly the benchmark runs, which helps when you
want to see where an instruction is used.

## When a test fails

The test output says what went wrong:

| Message | Meaning |
| --- | --- |
| Your simulator stopped at PC ... on instruction *x*: unsupported instruction | *x* is not in `decode()` and `execute()` yet. Add it. |
| `Final memory differs from correct_out.hex` | The program ran to the end but computed something wrong. The lines below name the variable from `program.c` and show the expected and actual values. Compare them with `program.c` to find which instruction gives the wrong result. |
| `Your simulator crashed: Segmentation fault` | Your C code crashed, usually by indexing an array out of range (for example `registers[...]` with a value above 31) or a bad pointer. |
| `timed out` | Your simulator never finished, often because the pc does not move on (for example a state that never sets `next_state`). |

Differences marked `(stack)` are local variables of the program; they
usually follow from a wrong value elsewhere, so fix the named variables first.

## Branches and the delay slot (Level2)

A MIPS branch or jump does not take effect immediately: the instruction
right after it (the *delay slot*) always runs first, and only then does the
pc move to the target. The starter already does this for you, using `j` as
the worked example:

- In `execute()`, a branch or jump sets `branch_pending = 1` and
  `branch_target` to where execution continues after the delay slot.
- For a conditional branch that is **not** taken, still set
  `branch_pending = 1`, with `branch_target` = the address after the delay
  slot (the branch's own pc + 8).
- The starter's `fetch()` and `write_back()` then run the delay-slot
  instruction and move the pc to `branch_target` afterwards.

So for each branch you only need two things: the condition, and the target
address (the specification gives the formula for each instruction).

## What to implement

Work through each level's benchmarks in numerical order. The first examples
introduce the new functionality; later examples combine it with earlier levels.
Earlier levels do not require functionality introduced in later levels.

| Level | Focus |
| --- | --- |
| Level0 | Worked example: load two 32-bit values, add them and store the result. The required instructions are provided. |
| Level1 | Decode and execute additional arithmetic, bitwise operations, shifts and comparisons in straight-line programs. |
| Level2 | Execute conditions and loops using branches and jumps, including branch delay slots. |
| Level3 | Load and store 8-bit and 16-bit values, including signed and unsigned loads and preserving neighbouring bytes. |
| Level4 | Precise interrupts: accept external requests between instructions, save the return PC and update CP0 state, run the supplied interrupt code and return with ERET. Most benchmarks use interrupt ranges, so the request may arrive at any point: during loops, recursion, branch delay slots, byte and halfword updates, multiply/divide work, or while the program holds interrupts back with Status.IE. |

Both decoding and execution need extending. The starter already extracts the
instruction fields in `decode()` and provides examples in `execute()` and
`memory()`. `registers[32]` represents the general-purpose registers.

Levels0–4 assess correct execution only; cycles are reported, not graded.
Correct Levels 1 and 2 alone already make a solid result; the coursework
specification gives the marks for each Level.
Level99 is a separate, optional advanced challenge: make your design fast
(fewer cycles) and small (less area). Anything goes inside your CPU, for
example caches, prefetching or keeping several memory requests in flight,
as long as every Level0–4 benchmark still passes. Level99 programs use a
64 KB memory image (addresses `0x9FC00000` to `0x9FC0FFFF`; Levels 0–4 use
4 KB) with tens of kilobytes of data, so the memory latency has to be
hidden rather than avoided. Each Level99 benchmark builds its data from the
`seed` variable in its program; for marking, the same programs run with
different seeds. They are scored by cost = cycles × (1 + area / 2048 + (area / 4096)³),
compared with a simple baseline machine. `make test=level99` ends by
printing your area, speedup and estimated Level99 mark on the published seeds.
See the coursework specification for the full assessment rules.

### Hardware and area

The top of `simulator.c` has a **HARDWARE** region, framed by the
`HARDWARE: BEGIN` and `HARDWARE: END` lines. It holds your CPU's hardware:
every register, flag, buffer and cache that keeps its value from one cycle to
the next. **Put all global and `static` variables in this region.** Types
used in the region must be defined in it too.

`make check` checks these rules, and also rejects anything that would keep
state elsewhere (`malloc`, files, `setjmp`, system calls); `make test` runs
the same check first. These rules apply at every Level.

**Level99 only:** everything in the region is your design's **area**, which
`make check` reports. For Levels 0–4 you can ignore the area.

## Understanding the files

| File | Purpose |
| --- | --- |
| `simulator.c` | Your implementation, including CPU state, decoding, execution and interrupt handling. |
| `uun.txt` | Your student identification, submitted with `simulator.c`. |
| `Makefile` | Build and test commands. |
| `toolkit/` | Provided `main.c`, `coursework.h`, `coursework.o`, compiler, build rules and test tools. Keep these files unchanged. |
| `benchmarks/` | Numbered C programs and reference outputs, grouped by level. |

Each benchmark includes `program.c` and `correct_out.hex`. The supplied tools
compile `program.c` without optimisation (`-O0`) and generate `program.s` and
`mem_in.hex`. **Your simulator executes the machine instructions in memory; it
does not parse C or assembly source.**

For Level4, `interrupt.c` supplies the interrupt routine. The compilation tools
also generate `interrupt.in`, which describes the external requests separately
from the memory image. The interrupt routine's machine code remains part of
`mem_in.hex`. The framework loads the event file; `next_cycle()` returns the
interrupt signal for each cycle; `interrupt()` handles it every cycle,
whatever state the CPU is in, and implements the CPU's response. Interrupts are **precise**: let the current instruction finish and
accept a request only between two instructions (never before a delay-slot
instruction).

In `program.c`, `// @interrupt external NAME` marks where a request starts. If
it is followed later by `// @interrupt end`, the request arrives at some point
between the two lines (an *interrupt range*). The test runs such benchmarks
several times with the interrupt landing at different points; a correct
simulator gives the same result every time.

You do not need to write a compiler, parse hex files, or implement terminal input
and output. `correct_out.hex` and reference cycle files are for testing only;
your simulator must compute its results from the supplied inputs.

## Building and running directly

`make` creates **`build/main`**, the executable that runs your simulator.
It compiles `simulator.c` into `build/simulator.o` and `toolkit/main.c` into
`build/main.o`, then links both with the supplied `toolkit/coursework.o`.

After the benchmark inputs have been generated, you can run it directly:

```sh
./build/main benchmarks/Level0/01_load_add_store
```

This writes the final memory image to `software_mem_out.hex` in that benchmark's
folder. Direct execution does not compare it with the reference; use `make test`
for that check.

To compile or run a benchmark separately, use its full directory name:

```sh
make compile=Level1/04_bitwise_not
make software=Level1/04_bitwise_not
```

`compile` generates the simulator input. `software` runs your simulator and
writes `software_mem_out.hex`; use `test` to check that output against the
reference.

## Cleaning generated files

From the coursework folder:

```sh
make clean
```

This removes the simulator build and generated benchmark files, including
assembly, memory inputs, execution outputs and interrupt event files. It keeps
the C sources and `correct_out.hex`. The next test run regenerates the inputs
using the bundled compilation toolkit.
