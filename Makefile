CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99
LDLIBS = -lglut -lGLU -lGL -lm
SOURCES = main.c camera.c scene.c
TARGET = museu

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) camera.h scene.h
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LDLIBS)

clean:
	rm -f $(TARGET)
