#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

#define WRITES 5
#define ARRAY_SIZE 64

static char shared[ARRAY_SIZE] = "пусто";
static int running = 1;
static sem_t sem;

static long own_tid(void)
{
	return (long)syscall(SYS_gettid);
}

static void *reader(void *arg)
{
	char copy[ARRAY_SIZE];
	int alive;

	(void)arg;

	for (;;) {
		sem_wait(&sem);
		alive = running;
		memcpy(copy, shared, sizeof(copy));
		sem_post(&sem);

		if (!alive)
			break;

		printf("читатель tid %ld массив \"%s\"\n", own_tid(), copy);
		fflush(stdout);
		usleep(500000);
	}

	return NULL;
}

static void *writer(void *arg)
{
	int i;

	(void)arg;

	for (i = 1; i <= WRITES; i++) {
		sleep(1);

		sem_wait(&sem);
		snprintf(shared, sizeof(shared), "запись %d", i);
		sem_post(&sem);

		printf("писатель tid %ld записал \"запись %d\"\n", own_tid(), i);
		fflush(stdout);
	}

	sem_wait(&sem);
	running = 0;
	sem_post(&sem);

	return NULL;
}

int main(void)
{
	pthread_t rd, wr;

	if (sem_init(&sem, 0, 1) != 0) {
		perror("sem_init");
		return 1;
	}

	printf("главный tid %ld запускает читателя и писателя\n", own_tid());
	fflush(stdout);

	if (pthread_create(&wr, NULL, writer, NULL) != 0) {
		perror("pthread_create writer");
		return 1;
	}
	if (pthread_create(&rd, NULL, reader, NULL) != 0) {
		perror("pthread_create reader");
		return 1;
	}

	pthread_join(wr, NULL);
	pthread_join(rd, NULL);
	sem_destroy(&sem);

	printf("главный tid %ld потоки завершились\n", own_tid());
	return 0;
}
