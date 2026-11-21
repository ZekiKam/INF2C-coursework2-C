CASE ?= ../../benchmarks/Level0/01_load_add_store
HELPERS := $(shell python3 image_audit.py "$(CASE)")
.PHONY: compile
compile: $(CASE)/mem_in.hex $(CASE)/program.s $(CASE)/interrupt.in $(CASE)/build/program.json

$(CASE)/mem_in.hex $(CASE)/program.s $(CASE)/interrupt.in $(CASE)/build/program.json &: $(CASE)/program.c $(wildcard $(CASE)/interrupt.c $(CASE)/*.h) compile.py annotations.py image_audit.py start.s link.ld race_start.s race.ld foundation_start.s foundation.ld $(HELPERS)/helper.c $(HELPERS)/helper.h interrupt_start.s interrupt_entry.s interrupt.ld interrupt_helpers.c Makefile compile.mk
	@echo "Compiling program.c..."
	@python3 compile.py "$(CASE)/program.c"
