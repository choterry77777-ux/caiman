CC ?= cc
CFLAGS ?= -O2
WARN = -std=gnu11 -Wall -Wextra -Wshadow -Wno-missing-field-initializers
SRC = src/lex.c src/parse.c src/compile.c src/value.c src/vm.c src/lib.c src/json.c
POSIX = src/posix.c src/main.c
HEADERS = src/caiman.h src/messages.h src/ops.h
PREFIX ?= /usr/local
LIBS = -lm
ifeq ($(shell uname),Darwin)
LIBS += -ledit
endif

caiman: $(SRC) $(POSIX) $(HEADERS)
	$(CC) $(WARN) $(CFLAGS) -o $@ $(SRC) $(POSIX) $(LIBS)

build/caiman-asan: $(SRC) $(POSIX) $(HEADERS)
	@mkdir -p build
	$(CC) $(WARN) -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=undefined -DCAIMAN_CLEANUP -o $@ $(SRC) $(POSIX) $(LIBS)

asan: build/caiman-asan

# Needs a clang with the wasm32 target and wasm-ld, for example Homebrew's llvm and lld.
WASM_CC ?= /opt/homebrew/opt/llvm/bin/clang
WASM_LD ?= /opt/homebrew/bin/wasm-ld
wasm: build/caiman.wasm
build/caiman.wasm: $(SRC) $(HEADERS) wasm/host.c wasm/libc.c wasm/include/stdlib.h wasm/include/string.h
	@mkdir -p build
	$(WASM_CC) --target=wasm32 $(WARN) -O2 -flto -ffreestanding -fvisibility=hidden -mbulk-memory -isystem wasm/include -nostdlib \
	  -fuse-ld=$(WASM_LD) -Wl,--no-entry -Wl,--gc-sections -Wl,--strip-all -Wl,-z,stack-size=1048576 -Wl,--max-memory=134217728 \
	  -o $@ $(SRC) wasm/host.c wasm/libc.c

# Four parts at a time, so the whole suite takes a few seconds.
check-with = for i in 1 2 3 4; do ./caiman tests/run.cai $(1) $$i/4 & p="$$p $$!"; done; \
	$(1) test tests & p="$$p $$!"; $(1) test examples & p="$$p $$!"; \
	for g in GUIDE.*.md AI.md; do ./caiman tests/guide.cai $(1) $$g & p="$$p $$!"; done; \
	r=0; for i in $$p; do wait $$i || r=1; done; exit $$r

test: caiman
	@$(call check-with,./caiman)

test-asan: caiman build/caiman-asan
	@$(call check-with,./build/caiman-asan)

test-stress: caiman build/caiman-asan
	@export CAIMAN_GC_STRESS=1; ./build/caiman-asan test tests

# HTTP server, command line and interactive mode
test-server: caiman
	python3 tests/server_test.py ./caiman

test-wasm: build/caiman.wasm
	node tests/wasm_test.mjs

# macOS with VS Code: installs the packed extension in a temporary profile
test-editor: caiman
	node tests/editor_test.mjs
	sh tests/vscode/run.sh

# Needs Google Chrome and the result of `make package`.
test-html:
	node tests/html_test.mjs dist/caiman-3.0.0.html

package: build/caiman.wasm
	python3 scripts/package.py

install: caiman
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 caiman $(DESTDIR)$(PREFIX)/bin/caiman

clean:
	rm -rf caiman build dist

.PHONY: asan wasm test test-asan test-stress test-server test-wasm test-editor test-html package install clean
