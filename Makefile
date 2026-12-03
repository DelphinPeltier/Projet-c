CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude $(shell sdl2-config --cflags 2>/dev/null)
LDFLAGS = $(shell sdl2-config --libs 2>/dev/null || echo -lSDL2) -lSDL2_ttf

BUILD_DIR = build
BIN_DIR = bin
EXEC = $(BIN_DIR)/sysmonitor

BACKEND_OBJS = $(BUILD_DIR)/memory.o $(BUILD_DIR)/cpu.o $(BUILD_DIR)/snapshot.o \
               $(BUILD_DIR)/history.o $(BUILD_DIR)/config.o $(BUILD_DIR)/disk.o \
               $(BUILD_DIR)/network.o $(BUILD_DIR)/process.o
OBJS = $(BUILD_DIR)/main.o $(BUILD_DIR)/gui.o $(BACKEND_OBJS)
TESTS = $(wildcard tests/test_*.c)

.PHONY: all clean run test

all: $(EXEC)

$(EXEC): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS) -o $(EXEC) $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: src/io/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) *.o prog

run: $(EXEC)
	./$(EXEC) etc/config.ini

test: $(BACKEND_OBJS)
	@for t in $(TESTS); do \
		bin=$${t%.c}; \
		echo "=== Test : $$t ==="; \
		$(CC) -Wall -Wextra -g -Iinclude $$t $(BACKEND_OBJS) -o $$bin || exit 1; \
		./$$bin || exit 1; \
		rm -f $$bin; \
	done
	@echo ">>> TOUS LES TESTS ONT REUSSI ! <<<"
