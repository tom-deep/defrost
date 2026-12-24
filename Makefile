CC     := aarch64-linux-gnu-gcc
CFLAGS := -Wall -Wextra -std=gnu11 -g -Ithird_party/bme280
VPATH  := src third_party/bme280

SRCS := $(wildcard src/*.c) third_party/bme280/bme280.c
OBJS := $(addprefix build/,$(notdir $(SRCS:.c=.o)))

build/bme280: $(OBJS)
	$(CC) $^ -o $@

build/%.o: %.c | build
	$(CC) $(CFLAGS) -MMD -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build

-include $(OBJS:.o=.d)