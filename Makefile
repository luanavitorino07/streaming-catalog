
CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -O2
INCLUDES = -Itad
MATH = -lm

SRC = $(wildcard src/*.c)

TARGET = programa

TEST_CATALOG = tests/test_catalog
TEST_CSV = tests/test_csv

.PHONY: all clean test test-catalog test-csv

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(TARGET) $(MATH)

$(TEST_CATALOG): tests/test_catalog.c src/Catalog.c
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@

$(TEST_CSV): tests/test_csv.c src/Catalog.c src/CSV.c
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@

test-catalog: $(TEST_CATALOG)
	./$(TEST_CATALOG)

test-csv: $(TEST_CSV)
	./$(TEST_CSV)

test: test-catalog test-csv

clean:
	rm -f $(TARGET) $(TEST_CATALOG) $(TEST_CSV)
