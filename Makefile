# Host-side unit tests only. The Flipper app itself is built with `ufbt`.
CC ?= gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -O1 -g
TESTS := $(patsubst tests/test_%.c,tests/bin/test_%,$(wildcard tests/test_*.c))
# Pure logic only; xr_draw.c needs the canvas API (see the preview target).
LOGIC := xr_keymap.c xr_signals.c

.PHONY: test clean
test: $(TESTS)
	@fail=0; for t in $(TESTS); do echo "== $$t"; $$t || fail=1; done; exit $$fail

tests/bin/test_%: tests/test_%.c $(LOGIC) $(wildcard xr_*.h) tests/check.h
	@mkdir -p tests/bin
	$(CC) $(CFLAGS) -o $@ $< $(LOGIC)

clean:
	rm -rf tests/bin

# Screen preview: renders xr_draw.c on the host with the firmware's own
# display library. Needs a firmware checkout: make preview FW=/path/to/flipperzero-firmware
FW ?=
.PHONY: preview
preview:
	@test -d "$(FW)/lib/u8g2" || { echo "set FW=/path/to/flipperzero-firmware"; exit 2; }
	@mkdir -p tests/bin build/preview
	$(CC) -std=c11 -O1 -w -ffunction-sections -Wl,--gc-sections -Itools/preview -I$(FW)/lib/u8g2 -o tests/bin/preview \
		tools/preview/preview.c xr_draw.c xr_keymap.c xr_signals.c \
		$(filter-out %/u8g2_glue.c,$(wildcard $(FW)/lib/u8g2/*.c))
	tests/bin/preview build/preview
