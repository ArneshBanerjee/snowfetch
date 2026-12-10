CC ?= cc
CFLAGS ?= -O2
C_LANGUAGE = -std=c11 -Wall -Wextra -Wpedantic
OBJECTS = main.o terminal.o scene.o landscape.o motion.o

.PHONY: all clean
all: snowfetch

snowfetch: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS) -lm

.c.o:
	$(CC) $(CPPFLAGS) $(C_LANGUAGE) $(CFLAGS) -c $< -o $@

main.o: terminal.h
terminal.o: terminal.h scene.h
scene.o landscape.o motion.o: scene.h scene_internal.h
motion.o: sprites.h

clean:
	$(RM) snowfetch $(OBJECTS)
