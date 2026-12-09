#ifndef SYSV_COMMON_H
#define SYSV_COMMON_H

#include <sys/ipc.h>
#include <sys/sem.h>

#define SHM_KEY 0x6C616236
#define SEM_KEY 0x6C616237
#define MSG_SIZE 128

struct shared_data {
	unsigned long counter;
	char message[MSG_SIZE];
};

union semun {
	int val;
	struct semid_ds *buf;
	unsigned short *array;
	struct seminfo *__buf;
};

static int sem_lock(int semid)
{
	struct sembuf op;

	op.sem_num = 0;
	op.sem_op = -1;
	op.sem_flg = SEM_UNDO;
	return semop(semid, &op, 1);
}

static int sem_unlock(int semid)
{
	struct sembuf op;

	op.sem_num = 0;
	op.sem_op = 1;
	op.sem_flg = SEM_UNDO;
	return semop(semid, &op, 1);
}

#endif
