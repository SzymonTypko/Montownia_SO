CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700
LDFLAGS = 

SRC_DIR = src
PROG_DIR = programs
BIN_DIR = bin

COMMON_SRCS = $(SRC_DIR)/error_handler.c $(SRC_DIR)/logger.c $(SRC_DIR)/ipc_utils.c
COMMON_OBJS = $(COMMON_SRCS:.c=.o)
HEADERS = $(wildcard include/*.h)

TARGETS = $(BIN_DIR)/dyrektor \
          $(BIN_DIR)/dostawca \
          $(BIN_DIR)/pracownik \
          $(BIN_DIR)/kierowca

.PHONY: all clean dirs

all: dirs $(TARGETS)

dirs:
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/dyrektor: $(PROG_DIR)/dyrektor.c $(COMMON_OBJS) $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c %.o,$^) -o $@ $(LDFLAGS)

$(BIN_DIR)/dostawca: $(PROG_DIR)/dostawca.c $(COMMON_OBJS) $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c %.o,$^) -o $@ $(LDFLAGS)

$(BIN_DIR)/pracownik: $(PROG_DIR)/pracownik.c $(COMMON_OBJS) $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c %.o,$^) -o $@ $(LDFLAGS)

$(BIN_DIR)/kierowca: $(PROG_DIR)/kierowca.c $(COMMON_OBJS) $(HEADERS)
	$(CC) $(CFLAGS) $(filter %.c %.o,$^) -o $@ $(LDFLAGS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BIN_DIR) $(SRC_DIR)/*.o $(LOG_FILE) $(WAREHOUSE_STATE_FILE)