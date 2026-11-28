CC = gcc
CFLAGS = -Wall -Wextra

TARGET = FindFile
OBJECTS = main.o FindFile.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

main.o: main.c FindFile.h
	$(CC) $(CFLAGS) -c $< -o $@

FindFile.o: FindFile.c FindFile.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
