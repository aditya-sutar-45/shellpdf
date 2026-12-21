CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
PDFIUM_DIR := third_party/pdfium
NCURSES_CFLAGS := $(shell pkg-config --cflags ncurses)
NCURSES_LIBS := $(shell pkg-config --libs ncurses)
TARGET := bin/shellpdf
SOURCES := src/main.c src/pdf.c src/renderer.c src/base64.c src/terminal.c src/image.c src/ui/ui.c src/ui/layout.c src/ui/draw.c src/ui/input.c
TEST_SOURCES := $(wildcard test/*.c)
TEST_SUPPORT_SOURCES := src/base64.c
TEST_BINS := $(patsubst test/%.c,bin/tests/%,$(TEST_SOURCES))

.PHONY: all build run test clean

all: build

build: $(TARGET)

$(TARGET): Makefile $(SOURCES) $(wildcard include/*.h) $(wildcard src/ui/*.h) $(wildcard $(PDFIUM_DIR)/include/*.h) $(PDFIUM_DIR)/lib/libpdfium.so
	mkdir -p bin
	$(CC) $(CFLAGS) $(NCURSES_CFLAGS) -Iinclude -I$(PDFIUM_DIR)/include $(SOURCES) \
		-L$(PDFIUM_DIR)/lib -lpdfium $(NCURSES_LIBS) \
		-Wl,-rpath,'$$ORIGIN/../lib/shellpdf:$$ORIGIN/../$(PDFIUM_DIR)/lib' \
		-o $@

run:
	./$(TARGET)

test: $(TEST_BINS)
	@set -e; for test_bin in $(TEST_BINS); do echo "Running $$test_bin"; ./$$test_bin; done

bin/tests/%: test/%.c $(TEST_SUPPORT_SOURCES)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -Iinclude $< $(TEST_SUPPORT_SOURCES) -o $@

clean:
	rm -f $(TARGET) $(TEST_BINS)
