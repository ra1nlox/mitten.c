CC ?= gcc
CFLAGS ?= -Wall -Wextra -Wpedantic -std=gnu23
INSTALL_PREFIX ?= $(HOME)/opt/mittenc
BUILD_FOLDER ?= build

default: build

.PHONY: build clean install

build: mitten.h
	mkdir -p $(BUILD_FOLDER)/
	$(CC) $(CFLAGS) -DMITTEN_IMPLEMENTATION -x c -c -o $(BUILD_FOLDER)/mitten.o mitten.h
	$(CC) $(CFLAGS) -DMITTEN_IMPLEMENTATION -x c -fpic -shared -o $(BUILD_FOLDER)/libmitten.so mitten.h
	cd $(BUILD_FOLDER) && ar rcs libmitten.a mitten.o

install: build
	mkdir -p $(INSTALL_PREFIX)
	mkdir -p $(INSTALL_PREFIX)/include
	mkdir -p $(INSTALL_PREFIX)/lib
	cp $(BUILD_FOLDER)/libmitten.a $(INSTALL_PREFIX)/lib/
	cp $(BUILD_FOLDER)/libmitten.so $(INSTALL_PREFIX)/lib/
	cp mitten.h $(INSTALL_PREFIX)/include
	cp -r include $(INSTALL_PREFIX)/include

clean:
	rm -r $(BUILD_FOLDER)
