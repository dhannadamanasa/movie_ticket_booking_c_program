CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude

TARGET = movie_ticket_booking.exe
TEST_BIN = test_booking.exe

SRCS = src/main.c src/theatre.c src/booking.c
TEST_SRCS = tests/test_booking.c src/theatre.c src/booking.c

all: $(TARGET)

$(TARGET): $(SRCS) include/theatre.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRCS) include/theatre.h
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $(TEST_BIN)

clean:
	rm -f $(TARGET) $(TEST_BIN)

.PHONY: all test clean
