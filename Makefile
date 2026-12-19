CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra
CFLAGS  += -Iinclude
BIN     := bin

all: $(BIN)/knockd $(BIN)/knock

$(BIN):
	mkdir -p $(BIN)

$(BIN)/knockd: src/knockd.c src/util.c src/seq.c include/vaultgate.h | $(BIN)
	$(CC) $(CFLAGS) -o $@ src/knockd.c src/util.c src/seq.c

$(BIN)/knock: src/knock.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ src/knock.c

demo: all
	bash scripts/demo.sh

clean:
	rm -rf $(BIN)

.PHONY: all demo clean
