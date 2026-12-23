CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS ?= $(shell pkg-config --libs sdl2 2>/dev/null)
SOURCES := src/main.c src/mines.c src/records.c
BUILD := build
.PHONY: test desktop handheld clean

test:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) src/mines.c src/records.c tests/mines_test.c -o $(BUILD)/mines-test
	./$(BUILD)/mines-test

desktop:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $(SOURCES) -o $(BUILD)/brick-mines $(SDL_LIBS)

handheld:
	test -n "$(CROSS_COMPILE)"
	mkdir -p "$(BUILD)/Brick Mines.pak"
	$(CROSS_COMPILE)gcc $(CFLAGS) -I$(PREFIX)/include/SDL2 -I$(PREFIX)/include $(shell pkg-config --cflags sdl2 2>/dev/null) $(SOURCES) -o "$(BUILD)/Brick Mines.pak/brick-mines" -L$(PREFIX)/lib -L$(PREFIX)/lib/$(CROSS_TRIPLE) $(shell pkg-config --libs sdl2 2>/dev/null || echo -lSDL2)
	cp pak/launch.sh "$(BUILD)/Brick Mines.pak/launch.sh"
	chmod +x "$(BUILD)/Brick Mines.pak/launch.sh" "$(BUILD)/Brick Mines.pak/brick-mines"

clean:
	rm -rf $(BUILD)
