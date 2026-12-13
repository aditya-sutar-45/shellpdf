CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
PDFIUM_DIR := third_party/pdfium
TARGET := bin/shellpdf
SOURCES := src/main.c src/pdf.c src/renderer.c src/exporter.c

.PHONY: all build run clean

all: build

build: $(TARGET)

$(TARGET): $(SOURCES) $(wildcard include/*.h) $(wildcard $(PDFIUM_DIR)/include/*.h) $(PDFIUM_DIR)/lib/libpdfium.so
	mkdir -p bin
	$(CC) $(CFLAGS) -Iinclude -I$(PDFIUM_DIR)/include $(SOURCES) \
		-L$(PDFIUM_DIR)/lib -lpdfium \
		-Wl,-rpath,'$$ORIGIN/../$(PDFIUM_DIR)/lib' \
		-o $@

run:
	./$(TARGET)

clean:
	rm -f $(TARGET)
