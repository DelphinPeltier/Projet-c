CC = gcc
CFLAGS = -Wall -Wextra -Iinclude $(shell sdl2-config --cflags 2>/dev/null)
LDFLAGS = $(shell sdl2-config --libs 2>/dev/null || echo -lSDL2) -lSDL2_ttf

EXEC = prog
BACKEND_OBJS = memory.o cpu.o snapshot.o history.o config.o disk.o network.o process.o
OBJS = main.o gui.o $(BACKEND_OBJS)
TESTS = $(wildcard tests/test_*.c)

all: $(EXEC)

$(EXEC): $(OBJS)
	$(CC) $(OBJS) -o $(EXEC) $(LDFLAGS)

%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: src/io/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(EXEC)

run: $(EXEC)
	./$(EXEC)

.PHONY: all clean run test

test: $(BACKEND_OBJS)
	@for t in $(TESTS); do \
		bin=$${t%.c}; \
		echo "=== Test : $$t ==="; \
		$(CC) -Wall -Wextra -Iinclude $$t $(BACKEND_OBJS) -o $$bin || exit 1; \
		./$$bin || exit 1; \
		rm -f $$bin; \
	done
	@echo ">>> TOUS LES TESTS ONT REUSSI ! <<<"