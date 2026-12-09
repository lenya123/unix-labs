#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>
#include <time.h>
#include <unistd.h>

#include "sysv_common.h"

static volatile sig_atomic_t stop;

static void on_signal(int sig)
{
	(void)sig;
	stop = 1;
}

int main(void)
{
	int shmid, semid;
	struct shared_data *data;
	union semun arg;
	unsigned long n = 0;

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	shmid = shmget(SHM_KEY, sizeof(struct shared_data), IPC_CREAT | 0666);
	if (shmid < 0) {
		perror("shmget");
		return 1;
	}

	data = shmat(shmid, NULL, 0);
	if (data == (void *)-1) {
		perror("shmat");
		return 1;
	}

	semid = semget(SEM_KEY, 1, IPC_CREAT | 0666);
	if (semid < 0) {
		perror("semget");
		return 1;
	}

	arg.val = 1;
	if (semctl(semid, 0, SETVAL, arg) != 0) {
		perror("semctl SETVAL");
		return 1;
	}

	printf("передатчик pid %d shm и семафор готовы\n", getpid());
	fflush(stdout);

	while (!stop) {
		time_t t = time(NULL);
		struct tm tm;
		char stamp[32];

		localtime_r(&t, &tm);
		strftime(stamp, sizeof(stamp), "%H:%M:%S", &tm);

		if (sem_lock(semid) != 0) {
			if (errno == EINTR)
				continue;
			perror("semop");
			break;
		}
		snprintf(data->message, sizeof(data->message),
		         "время %s pid %d", stamp, getpid());
		data->counter = ++n;
		sem_unlock(semid);

		printf("передатчик pid %d отправил запись %lu\n", getpid(), n);
		fflush(stdout);
		sleep(3);
	}

	printf("передатчик pid %d чистит shm и семафор\n", getpid());
	shmdt(data);
	shmctl(shmid, IPC_RMID, NULL);
	semctl(semid, 0, IPC_RMID);
	return 0;
}
