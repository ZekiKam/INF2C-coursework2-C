# Test results for `simulator.c`

Tested version: commit `6b64362` ("Completed Level99 improvement 2"), with
the Stage 3 instruction cache. **`simulator.c` was not modified.** All tests
ran on a copy.

## Summary

| What | Result |
|---|---|
| Functional and edge-case tests (4 memory configurations × 94 tests) | **376 / 376 pass** |
| Same tests under AddressSanitizer + UndefinedBehaviorSanitizer | **376 / 376 pass**, no memory errors, no undefined behaviour |
| Compiler warnings with the official flags (`-std=c11 -Wall -Wextra -Wpedantic`) | **none** |
| `check_state.py` (hardware rules) | passes, **area 868 bytes** |
| Mutation check: deliberately broken copies of your code | **22 / 24 caught** (the 2 not caught are explained below; neither is a bug) |
| **Errors found in your code** | **none.** No fixes needed |

The tests found no bugs, so nothing needed fixing. There are a few notes and
risks at the end (§6). None of them affects correctness on the benchmarks.

---

## 1. How it was tested

The toolkit's `coursework.o` only links on Linux/DICE, so I wrote a
standalone harness. It `#include`s your `simulator.c` unchanged and replaces
`coursework.o` with a memory model built from the Level99 specification:

- 50-cycle latency, **one new request per cycle**, **at most 16 in flight**,
  and a request keeps its place until it is acked;
- asking again for an in-flight read returns true (one shared request);
- a different write to an address with a write in flight is refused;
- 64 KB image with the **0x9fc (cached) and 0xbfc (uncached) aliases** of
  the same physical memory;
- **device rules:** `0x?fff0000–0x?fff000c`. Any other request while a
  device store is un-acked is an error. Device reads return a changing value
  (so a cached device read would show up). A store to `…000c` acknowledges
  the interrupt lines, as `acknowledge_interrupt()` does;
- **completion word** at offset `0x10c` (either alias). Sending it while
  another write is still in flight is an error;
- reads outside the image are `SIM_INVALID_MEMORY_ACCESS`, misaligned
  accesses are errors, there's a cycle limit, and a 20-second watchdog
  catches a hang inside one cycle.

Programs are written as MIPS machine words, using the same layout as the real
benchmarks: reset at `0xbfc00000`, a startup that sets Config.K0 and jumps
into the `0x9fc` alias, the interrupt vector at `0xbfc00380`, and the
completion store. Every expected value is computed independently in C.

The whole suite runs in **4 memory configurations**:

1. **spec:** latency 50;
2. latency 50 with **40% of new requests randomly refused**;
3. latency 1;
4. latency 7 with 20% random refusals.

Configurations 2–4 aren't what the marker uses. They check that the design
never depends on exact timing. A bug that only appears with one ordering of
events would show up here.

---

## 2. Instruction tests (Levels 1–3)

| Test | Checks | Result |
|---|---|---|
| `addu subu and or xor nor slt sltu sllv srlv mul movz mult multu` (and `mfhi`/`mflo`) on **all 144 pairs** of 12 edge values (0, 1, 2, 0x7fffffff, 0x80000000, 0xffffffff, 0xfffffffe, 0x12345678, 0xffff, 0x8000, 31, 33) | 2304 | ✅ |
| `addiu slti sltiu andi ori xori` with immediates 0, 1, 0x7fff, **0x8000**, **0xffff**, 0x1234 (sign- vs zero-extension); `sll srl sra` by 0, 1, 4, 15, 16, 31; `lui`; writes to `$0` ignored; `rd == rs` aliasing; `mthi/mtlo` | 663 | ✅ |
| `beq bne` on all 25 value pairs; `blez bgtz bltz bgez` on 0, 1, −1, 0x80000000, 0x7fffffff (taken and not taken, delay slot always runs); backward loop with work in the delay slot; branch over 300 instructions; `j`, `jal`, `jr`, `jalr rd`, `jalr $31` link values | 79 | ✅ |
| `lb lbu` at all 4 byte offsets, `lh lhu` at both halves, `lw`, on words with 0x80/0x7f/0x8000/0x7fff patterns; negative offsets; `sb` to each lane and `sh` to each half (upper bits of rt ignored); store via 0x9fc alias then load via 0xbfc and the reverse; store-then-load of the same word ×8; load into `$0` | 90 | ✅ |
| CP0: Config only bits 2:0 writable (0x80000083 after startup, 0x80000087, 0x80000080); Status reset value 0x00400004 and readback; Cause only IP1:0 (bits 9:8) writable; EPC readback | 9 | ✅ |

## 3. Error tests

Each test runs a program containing one bad instruction. It checks that the
right error code is reported **at the right PC**.

**51 invalid encodings → `SIM_UNSUPPORTED_INSTRUCTION` (1): all ✅**
- Non-zero `shamt` on every R-type ALU op, `sllv/srlv`, `movz`, `jr`, `jalr`, `mul`, `mult`.
- Non-zero `rs` on `sll/srl/sra` and `lui`.
- Non-zero `rt/rd` on `jr`, `jalr`, `mfhi/mthi/mflo/mtlo`, `mult/multu`.
- `rt ≠ 0` on `blez/bgtz`; REGIMM `rt` = 2, 16, 17.
- SPECIAL2 funct 0; `mfc0/mtc0` on unsupported registers (9, 15), with `sel ≠ 0`, or with non-zero bits 10:6; COP0 `rs = 1`.
- Instructions outside the set: `add sub div srav movn syscall addi`, opcode 0x3f, `0xffffffff`.

**7 delay-slot cases → `SIM_INVALID_DELAY_SLOT` (3): all ✅**
- `beq` in the delay slot of `j`.
- `j` in the delay slot of a **not-taken** `beq`.
- `jal` in the delay slot of `jr`.
- `jr` in the delay slot of `jalr`.
- `eret` in a delay slot.
- `bltz` in the delay slot of `bgez`.
- `jalr` in the delay slot of `bne`.

## 4. Interrupt tests (Level 4)

| Test | Result |
|---|---|
| **Precise interrupts at every possible arrival cycle.** A 4,172-cycle workload has loops, calls, branch delay slots, `mult`, byte/half stores, a load of a code word, and two functions that share a cache slot. The interrupt was raised at **each of the 4,177 cycles** in turn. Every run checks that final results equal the no-interrupt run, the handler ran exactly once, **EPC never points at a delay slot**, Status at entry has EXL set, and Cause at entry has only IP2 set and BD/ExcCode clear | ✅ 4177/4177 (spec config; every 7th cycle under random refusals: all ✅) |
| Interrupt wakes a **register-only spin loop** (`beq $k1,$0,self`). This needs your 1000-step cap, otherwise the CPU spins forever inside one cycle | ✅ |
| Two separate interrupts | ✅ handler ran twice |
| Line 1 raised **while the handler is running** (EXL = 1): held off, then taken right after `eret` | ✅ |
| Masking: IE = 0, IM2 = 0, EXL = 1, ERL = 1 each block the interrupt; IE = 1 + IM2 = 1 takes it | ✅ all 5 |
| Each external line 0–4 sets Cause bit 10–14 and is taken with its own IM bit; each is masked when only a different IM bit is set | ✅ all 10 |
| Cause shows the lines (0x5400 for lines 0, 2, 4) even while interrupts are disabled | ✅ |
| Software interrupt (writing Cause.IP0 with IM0 + IE set) is taken, with EPC = the next instruction. *Depends on the spec: standard MIPS does this, and your code does too* | ✅ |

## 5. Level99 cache and memory-rule tests

| Test | Result |
|---|---|
| Three functions **512 bytes apart (same cache slot)**, called in turn 40 times (eviction while words are still on their way) | ✅ |
| Loop body of 1.2 KB, bigger than the 512-byte cache (thrashing) | ✅ |
| Branch in **word 7** of a line with its delay slot in the next line; targets at word 7 and word 0 | ✅ |
| Loads of code words: the load's own address, words the cache has **in flight**, and words already prefetched (21 cases) | ✅ |
| 60 device stores (`sw/sb/sh`, both `0xbfff…` and `0x9fff…`) while the prefetcher is active: **no request was ever sent before a device store was acked** | ✅ |
| Device reads are not cached (two reads give two different values) | ✅ |
| The whole immediate-ALU program run from the **uncached 0xbfc alias** | ✅ |
| Completion via the `0xbfc0010c` alias | ✅ |
| Never more than 16 requests in flight, one new request per cycle | ✅ |

---

## 6. Findings, risks and notes (nothing needs fixing)

1. **No functional errors found.** Every test passed in all 4 memory
   configurations and under the sanitizers.

2. **Mutation check (do the tests catch bugs?)** I made 24 broken copies of
   your code, each with one plausible mistake. The suite caught **22**,
   including:
   - signed vs unsigned `mult`, logical `sra`, `sltiu` without
     sign-extension, `lb/lh` not sign-extended, `jal` linking `pc+4`,
     inverted `movz`;
   - a missing reserved-field check, a missing delay-slot check, unmasked
     Cause/Config writes;
   - `eret` not clearing EXL, interrupts accepted in a delay slot or with
     EXL/ERL set, EPC = pc + 4, the missing `interrupt()` call between
     instructions;
   - prefetching during a device store, evicting a slot with requests still
     in flight, a hit check that ignores the tag, no step cap, never
     collecting arrived words, `sb` writing a whole word.

   The two it **didn't** catch, and why that's fine:
   - *Removing the guard in `try_read_data`.* `collect_arrived_words()` runs
     **before** the CPU stages every cycle, so the cache always takes a
     shared word before the load can. The guard can never change the
     outcome. It's harmless and safe to keep.
   - *Masking `sllv`'s shift with 63 instead of 31.* On this Mac (ARM)
     the hardware masks shift amounts itself, so the result didn't change.
     Your code correctly uses `& 31`.

3. **Self-modifying code (informational).** If a program stores a new
   instruction over code that is already in the I-cache, your simulator
   keeps running the **old** cached copy. That's normal for a real cache, and
   the `-O0` C benchmarks never write to their own code, so it shouldn't
   matter. It would need handling if you later add a store buffer or D-cache
   that touches code addresses.

4. **Performance note.** The slot-conflict test (three functions in the same
   slot) took ~180 cycles per call: each call evicts another's line. The
   benchmarks' hot loops probably fit, but `29_code_footprint` is built to
   stress the I-cache. More slots, or a 2-way design, would help there,
   at the cost of area.

5. **9 prefetch reads were still in flight when the program finished.**
   That's harmless: simulation stops as soon as the completion word lands.

6. **Cosmetic only:**
   - The comment above `fetch()` still describes the old memory fetch.
   - "hat" should be "that" in the comment above `choose_line_prefetch()`.
   - Condition 3 in the `pause_prefetcher` comment says "write is ok", which
     reads as the opposite of what the code does.

7. **`Guidelines.md` was not found in the repo.** The rules came from
   `toolkit/coursework.h`, `toolkit/guide.md`, the Level99 specification
   text you pasted, and the toolkit's startup and linker files.

## 7. Limits of this testing

- The memory model follows the written spec, but it isn't the real
  `coursework.o`. Behaviour the spec leaves open (for example, which side
  gets a shared in-flight read) may differ. Your `make test` runs on DICE
  remain the final word.
- Reserved-field rules follow standard MIPS32. If the specification's
  instruction table differs for any instruction, trust the table.
- Cycle counts here aren't comparable to the benchmark speedups. They come
  from small test programs.
