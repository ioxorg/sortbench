# Explicit LLVM pipeline for the clang-specific C sources in this directory,
# tuned for a single machine.
#
#   .c ──clang -emit-llvm──▶ .bc ──llvm-link──▶ linked.bc   (whole program as one IR module)
#      ──opt internalize,O3──▶ opt.bc                       (dead code removed, calls specialized)
#      ──llc -mcpu=$(CPU)──▶ .o ──clang -dead_strip──▶ binary
#
# Build variants (each a separate binary, so every step can be measured):
#   plain        ordinary `clang -O3`, one translation unit at a time (reference)
#   wpo          whole-program IR + O3, Darwin's default CPU model (apple-m1)
#   wpo-m4       ... + tuned for $(CPU)
#   wpo-m4-pgo   ... + profile-guided optimization          <- the final build
#
# Targets:
#   make                 build the final binary (build/sortbench-bench)
#   make bench           run it
#   make variants        build every variant
#   make test            test-asan + test-optimized
#   make test-asan       tests with AddressSanitizer + UBSan (-O1 -g)
#   make test-optimized  tests through the full optimizing pipeline
#   make inspect         readable IR, assembly and an llvm-mca report in build/inspect/
#   make lint / fmt      clang-format + clang-tidy / reformat
#   make sizes           compare binary sizes
#   make clean

LLVM_BIN ?= $(shell brew --prefix llvm 2>/dev/null)/bin
CLANG         := $(LLVM_BIN)/clang
OPT           := $(LLVM_BIN)/opt
LLC           := $(LLVM_BIN)/llc
LLVM_LINK     := $(LLVM_BIN)/llvm-link
LLVM_DIS      := $(LLVM_BIN)/llvm-dis
LLVM_PROFDATA := $(LLVM_BIN)/llvm-profdata
LLVM_MCA      := $(LLVM_BIN)/llvm-mca
CLANG_FORMAT  ?= clang-format
CLANG_TIDY    ?= clang-tidy

# The machine to tune for. `llc -mtriple=arm64-apple-macos -mcpu=help` lists them.
CPU          ?= apple-m4
BASELINE_CPU ?= apple-m1
# Seed for the PGO training run; deliberately not the benchmark's seed (42).
TRAIN_SEED   ?= 7
# Function to analyse with llvm-mca in `make inspect`.
MCA_FUNC     ?= bench_radix

SDK      := $(shell xcrun --show-sdk-path 2>/dev/null)
LIB_SRC  := $(addprefix src/,quadratic.c divide.c hybrid.c distribution.c best.c)
HEADERS  := $(wildcard src/*.h include/*.h)
ALL_SRC  := $(LIB_SRC) bench/bench.c tests/test_sorts.c
B        := build

WARNINGS := -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow \
            -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Werror
COMMON   := -std=c17 -isysroot $(SDK) -Iinclude -Isrc $(WARNINGS)
# Front end only: -O3 semantics (TBAA, lifetimes, no optnone) but no LLVM
# passes, so `opt` runs the whole optimization pipeline on the linked program.
FRONTEND_FLAGS := $(COMMON) -O3 -Xclang -disable-llvm-passes
# Only `main` stays externally visible; everything else becomes internal, which
# lets O3 delete unused code and specialize functions for their actual callers.
OPT_FLAGS      := -passes='internalize,default<O3>' -internalize-public-api-list=main
LLC_FLAGS      := -O3 -filetype=obj
LINK_FLAGS     := -isysroot $(SDK) -Wl,-dead_strip

PROFDATA := $(B)/pgo/merged.profdata
FINAL    := $(B)/sortbench-bench

.PHONY: all bench variants test test-asan test-optimized inspect lint fmt sizes clean
.DELETE_ON_ERROR:

all: $(FINAL)

$(FINAL): $(B)/wpo-m4-pgo/sortbench-bench
	cp $< $@

# ---- Front end + link, once per CPU and program -----------------------------
# $(1) = CPU, $(2) = program name, $(3) = source with main()
define FRONTEND
$(B)/ir/$(1)/$(2)/linked.bc: $(LIB_SRC) $(3) $(HEADERS)
	@mkdir -p $$(@D)
	@for src in $(LIB_SRC) $(3); do \
	  echo "  clang -emit-llvm -mcpu=$(1)  $$$$src"; \
	  $(CLANG) $(FRONTEND_FLAGS) -mcpu=$(1) -emit-llvm -c $$$$src \
	    -o $$(@D)/$$$$(basename $$$$src .c).bc || exit 1; \
	done
	$(LLVM_LINK) $$(addprefix $$(@D)/,$$(notdir $$(patsubst %.c,%.bc,$(LIB_SRC) $(3)))) -o $$@
endef
$(eval $(call FRONTEND,$(CPU),bench,bench/bench.c))
$(eval $(call FRONTEND,$(BASELINE_CPU),bench,bench/bench.c))
$(eval $(call FRONTEND,$(CPU),tests,tests/test_sorts.c))

# ---- opt + llc + link, once per variant ------------------------------------
# $(1) = variant, $(2) = CPU, $(3) = program, $(4) = extra opt flags,
# $(5) = extra link flags, $(6) = extra prerequisites
define BACKEND
$(B)/$(1)/$(3).opt.bc: $(B)/ir/$(2)/$(3)/linked.bc $(6)
	@mkdir -p $$(@D)
	$(OPT) $(OPT_FLAGS) $(4) $$< -o $$@

$(B)/$(1)/$(3).o: $(B)/$(1)/$(3).opt.bc
	$(LLC) $(LLC_FLAGS) -mcpu=$(2) $$< -o $$@

$(B)/$(1)/sortbench-$(3): $(B)/$(1)/$(3).o
	$(CLANG) $(LINK_FLAGS) $(5) $$< -o $$@
endef
$(eval $(call BACKEND,wpo,$(BASELINE_CPU),bench,,,))
$(eval $(call BACKEND,wpo-m4,$(CPU),bench,,,))
$(eval $(call BACKEND,pgo-gen,$(CPU),bench,-pgo-kind=pgo-instr-gen-pipeline -vp-counters-per-site=8,-fprofile-generate,))
$(eval $(call BACKEND,wpo-m4-pgo,$(CPU),bench,-pgo-kind=pgo-instr-use-pipeline -profile-file=$(PROFDATA),,$(PROFDATA)))
$(eval $(call BACKEND,test,$(CPU),tests,,,))

# ---- Reference build: plain per-file -O3 with the same LLVM -----------------
$(B)/plain/sortbench-bench: $(LIB_SRC) bench/bench.c $(HEADERS)
	@mkdir -p $(@D)
	$(CLANG) $(COMMON) -O3 -mcpu=$(BASELINE_CPU) $(LIB_SRC) bench/bench.c $(LINK_FLAGS) -o $@

# ---- Sanitizer build of the tests ------------------------------------------
$(B)/asan/sortbench-tests: $(LIB_SRC) tests/test_sorts.c $(HEADERS)
	@mkdir -p $(@D)
	$(CLANG) $(COMMON) -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined \
	  -fno-sanitize-recover=all $(LIB_SRC) tests/test_sorts.c -o $@

# ---- PGO training ----------------------------------------------------------
$(PROFDATA): $(B)/pgo-gen/sortbench-bench
	@mkdir -p $(@D)
	rm -f $(@D)/*.profraw
	LLVM_PROFILE_FILE=$(@D)/train-%p.profraw $< $(TRAIN_SEED) > $(@D)/training.log
	$(LLVM_PROFDATA) merge -o $@ $(@D)/*.profraw

# ---- Convenience targets ---------------------------------------------------
bench: $(FINAL)
	./$(FINAL)

variants: $(B)/plain/sortbench-bench $(B)/wpo/sortbench-bench $(B)/wpo-m4/sortbench-bench \
          $(B)/wpo-m4-pgo/sortbench-bench

test: test-asan test-optimized

test-asan: $(B)/asan/sortbench-tests
	@echo "== tests: AddressSanitizer + UBSan"
	./$<

test-optimized: $(B)/test/sortbench-tests
	@echo "== tests: whole-program IR + O3 + $(CPU)"
	./$<

inspect: $(B)/wpo-m4-pgo/bench.opt.bc
	@mkdir -p $(B)/inspect
	$(LLVM_DIS) $(B)/ir/$(CPU)/bench/linked.bc -o $(B)/inspect/1-linked.ll
	$(LLVM_DIS) $< -o $(B)/inspect/2-optimized.ll
	$(LLC) -O3 -mcpu=$(CPU) -filetype=asm $< -o $(B)/inspect/3-$(CPU).s
	awk '/^_$(MCA_FUNC):/{p=1} p{print} p&&/\.cfi_endproc/{exit}' $(B)/inspect/3-$(CPU).s \
	  > $(B)/inspect/$(MCA_FUNC).s
	$(LLVM_MCA) -mtriple=arm64-apple-macos -mcpu=$(CPU) $(B)/inspect/$(MCA_FUNC).s \
	  > $(B)/inspect/4-mca-$(MCA_FUNC).txt
	@echo "IR, assembly and llvm-mca report written to $(B)/inspect/"
	@head -12 $(B)/inspect/4-mca-$(MCA_FUNC).txt

lint:
	$(CLANG_FORMAT) --dry-run --Werror $(ALL_SRC) $(HEADERS)
	$(CLANG_TIDY) --quiet $(LIB_SRC) -- $(COMMON)

fmt:
	$(CLANG_FORMAT) -i $(ALL_SRC) $(HEADERS)

sizes: variants
	@ls -l $(B)/*/sortbench-bench | awk '{printf "%10d bytes  %s\n", $$5, $$9}'

clean:
	rm -rf $(B)
