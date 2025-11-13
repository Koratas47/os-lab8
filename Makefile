CC=gcc
CFLAGS=-Wall -O2 -pthread
SRC=src
BIN=bin

all: $(BIN)/producer_sem $(BIN)/producer_cond

$(BIN)/producer_sem: $(SRC)/producer_sem.c
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) $< -o $@

$(BIN)/producer_cond: $(SRC)/producer_cond.c
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -rf bin
