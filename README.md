# INF2C Computer Systems Coursework: MIPS32 Simulator

Write your entire MIPS32 simulator in **`simulator.c`**. Keep the supplied
function signatures and framework files unchanged.

## Getting started

Use **Linux x86-64** with a C11 compiler (such as GCC), GNU Make and Python 3.
The MIPS compiler is included in `toolkit/`; no separate download is needed.
Your GitHub account needs access to this repository.

```sh
git clone https://github.com/inf2c-cs-2627/coursework-Simulator.git
cd coursework-Simulator
make test=level0
```

**Level0 should pass without changes.** Then work through Levels 1–4 in order,
starting with `make test=level1/01`. Level99 is an optional challenge.

## Testing your work

Run these commands from the coursework folder:

```sh
make test=level1/04   # One benchmark
make test=level2      # All benchmarks in a level
make test             # All supplied benchmarks
make check            # Check your hardware state declarations
make clean            # Remove generated files
```

Each benchmark contains `program.c` and `correct_out.hex`. The test command
builds your simulator, generates `mem_in.hex`, runs the program and compares
your memory output with `correct_out.hex`. It reports missing instructions
and incorrect results. Failures in levels you have not implemented yet are expected.

Keep all global and `static` variables in the provided **HARDWARE** region
of `simulator.c`; `make check` checks this rule. Levels 0–4 assess correctness;
cycle count and area affect marks only in Level99.

`make` builds the simulator executable at **`build/main`**. `make clean`
keeps your C sources and reference outputs; the next test rebuilds what it needs.

## Submission

Submit **`simulator.c`** and **`uun.txt`**. Fill in your UUN, for example:

```text
UUN: s1111111
```

We mark your `simulator.c` using our own copies of all other components.
Follow the coursework specification for the requirements, marking rules,
submission location and deadline.

For interface details, implementation hints, debugging and Level99 guidance,
see the [simulator guide](toolkit/guide.md).
