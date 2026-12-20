CC = gcc
CFLAGS = -Wall -Wextra -O2 -shared -fPIC
PKG_FLAGS = $(shell pkg-config --cflags --libs gtk4 icu-i18n)
TARGET = libjalali-addon.so
SOURCE = src/addon.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET) $(PKG_FLAGS) -ldl

clean:
	rm -f $(TARGET)
