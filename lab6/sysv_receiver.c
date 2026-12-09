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

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	shmid = shmget(SHM_KEY, sizeof(struct shared_data), 0666);
	if (shmid < 0) {
		fprintf(stderr, "нет shm %s\n", strerror(errno));
		fprintf(stderr, "сначала запусти передатчик\n");
		return 1;
	}

	data = shmat(shmid, NULL, SHM_RDONLY);
	if (data == (void *)-1) {
		perror("shmat");
		return 1;
	}

	semid = semget(SEM_KEY, 1, 0666);
	if (semid < 0) {
		fprintf(stderr, "нет семафора %s\n", strerror(errno));
		return 1;
	}

	while (!stop) {
		time_t t = time(NULL);
		struct tm tm;
		char stamp[32];
		char copy[MSG_SIZE];
		unsigned long n;

		localtime_r(&t, &tm);
		strftime(stamp, sizeof(stamp), "%H:%M:%S", &tm);

		if (sem_lock(semid) != 0) {
			if (errno == EINTR)
				continue;
			perror("semop");
			break;
		}
		memcpy(copy, data->message, sizeof(copy));
		n = data->counter;
		sem_unlock(semid);

		printf("приемник pid %d время %s запись %lu принял %s\n",
		       getpid(), stamp, n, copy);
		fflush(stdout);
		sleep(3);
	}

	shmdt(data);
	return 0;
}
