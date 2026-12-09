CC     = gcc
CFLAGS = -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -O2
LDLIBS = -lrt

BINS = shm_sender shm_receiver

all: $(BINS)

$(BINS): %: %.c shm_common.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f $(BINS)

.PHONY: all clean
