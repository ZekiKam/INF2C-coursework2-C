# Tests: make test; make test=level2; make test=level1/04
.DEFAULT_GOAL := all
export MAKE
ifeq ($(origin hardware),command line)
$(error Hardware simulation is not included in the student toolkit)
endif
SHORTCUTS := $(foreach name,test software compile,$(if $(filter command line,$(origin $(name))),$(name)))
ifneq ($(strip $(SHORTCUTS)),)
ifneq ($(words $(SHORTCUTS)),1)
$(error Use one of test=, software= or compile=)
endif
SHORTCUT := $(strip $(SHORTCUTS))
SHORTCUT_CASE := $(strip $($(SHORTCUT)))
ifeq ($(SHORTCUT_CASE),)
$(error A benchmark name is required)
endif
.DEFAULT_GOAL := run-shortcut
.PHONY: run-shortcut
run-shortcut:
	@$(MAKE) --no-print-directory -s $(SHORTCUT) CASE="$(SHORTCUT_CASE)"
endif

CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS ?=
LDFLAGS ?=
LDLIBS ?=
CASE ?= Level0/01_load_add_store
TOOLKIT ?= toolkit

.PHONY: all check test run-test software compile clean
all: build/main

build:
	@mkdir -p $@

build/%.o: %.c toolkit/coursework.h | build
	@$(CC) $(CPPFLAGS) -Itoolkit $(CFLAGS) -c $< -o $@

build/main.o: toolkit/main.c toolkit/coursework.h | build
	@$(CC) $(CPPFLAGS) -Itoolkit $(CFLAGS) -c $< -o $@

build/main: build/main.o build/simulator.o toolkit/coursework.o
	@$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

compile:
ifneq ($(wildcard benchmarks/$(CASE)/build.py),)
	@python3 "benchmarks/$(CASE)/build.py"
else ifneq ($(wildcard $(TOOLKIT)/mips/compile.mk),)
	@$(MAKE) --no-print-directory -s -C $(TOOLKIT)/mips -f compile.mk compile CASE="$(abspath benchmarks/$(CASE))"
else
	@test -f "benchmarks/$(CASE)/mem_in.hex" || { echo 'Bundled compilation toolkit missing: $(TOOLKIT)/mips/compile.mk'; exit 1; }
endif

check: all
	@python3 toolkit/check_state.py build/simulator.o simulator.c

# test.py prints its own summary; a failed benchmark is not a make error.
test: all
	@python3 toolkit/test.py "$(if $(filter command line,$(origin test)),$(test),$(if $(filter command line environment,$(origin CASE)),$(CASE),))" || true

run-test: all compile
	@python3 toolkit/test.py --run-case "$(CASE)"

software: all compile
	@./build/main "benchmarks/$(CASE)"

clean:
	rm -rf build
	@python3 -c 'from pathlib import Path; cases=[Path("benchmarks/$(CASE)")] if "$(origin CASE)" in ("command line","environment") else [p.parent for p in Path("benchmarks").rglob("program.c")]; [(p.unlink() if p.exists() else None) for case in cases for name in ("program.s","interrupt.s","interrupt_entry.s","mem_in.hex","mem_out.hex","software_mem_out.hex","stdout.out","software_stdout.out","interrupt.in") for p in [case/name]]'
	@python3 -c 'from pathlib import Path; import shutil; cases=[Path("benchmarks/$(CASE)")] if "$(origin CASE)" in ("command line","environment") else [p.parent for p in Path("benchmarks").rglob("program.c")]; [shutil.rmtree(p/"build",ignore_errors=True) for p in cases]'
