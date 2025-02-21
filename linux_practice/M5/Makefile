CC = gcc
CFLAGS = -Wall -Wextra -O2
TARGET = system_info
SRC = system_info.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
