CC = gcc
CFLAGS = -Wall -Wextra -Iinclude $(shell sdl2-config --cflags 2>/dev/null)
LDFLAGS = $(shell sdl2-config --libs 2>/dev/null || echo -lSDL2) -lSDL2_ttf

EXEC = prog
OBJS = main.o memory.o cpu.o disk.o network.o gui.o snapshot.o history.o config.o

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