#ifndef SHM_COMMON_H
#define SHM_COMMON_H

#include <stddef.h>

#define SHM_NAME "/lab4_shm"
#define LOCK_PATH "/tmp/lab4_sender.lock"
#define MSG_SIZE 128

struct shared_data {
	unsigned long counter;
	char message[MSG_SIZE];
};

#endif
