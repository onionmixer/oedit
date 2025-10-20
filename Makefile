CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -D_XOPEN_SOURCE_EXTENDED
LDFLAGS = -lncursesw -lm

TARGET = oedit
SOURCES = text.c page.c prompt.c line.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean
