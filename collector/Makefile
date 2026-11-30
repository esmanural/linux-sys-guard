CC = gcc
CFLAGS = -Wall -Wextra -O2
TARGET = sys_collector

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) -o $(TARGET) main.c

clean:
	rm -f $(TARGET)