#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

#define READERS 10
#define WRITES 5
#define ARRAY_SIZE 64

static char shared[ARRAY_SIZE] = "пусто";
static int running = 1;
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

static long own_tid(void)
{
	return (long)syscall(SYS_gettid);
}

static void *reader(void *arg)
{
	long id = (long)arg;
	char copy[ARRAY_SIZE];

	for (;;) {
		pthread_mutex_lock(&mtx);
		if (!running) {
			pthread_mutex_unlock(&mtx);
			break;
		}
		memcpy(copy, shared, sizeof(copy));
		pthread_mutex_unlock(&mtx);

		printf("читатель %ld tid %ld массив \"%s\"\n", id, own_tid(), copy);
		fflush(stdout);
		usleep(400000);
	}

	return NULL;
}

static void *writer(void *arg)
{
	int i;

	(void)arg;

	for (i = 1; i <= WRITES; i++) {
		sleep(1);

		pthread_mutex_lock(&mtx);
		snprintf(shared, sizeof(shared), "запись %d", i);
		pthread_mutex_unlock(&mtx);

		printf("писатель tid %ld записал \"запись %d\"\n", own_tid(), i);
		fflush(stdout);
	}

	pthread_mutex_lock(&mtx);
	running = 0;
	pthread_mutex_unlock(&mtx);

	printf("писатель tid %ld закончил\n",
	       own_tid());
	fflush(stdout);
	return NULL;
}

int main(void)
{
	pthread_t readers[READERS];
	pthread_t wr;
	long i;

	printf("главный tid %ld запускает %d читателей и писателя\n",
	       own_tid(), READERS);
	fflush(stdout);

	if (pthread_create(&wr, NULL, writer, NULL) != 0) {
		perror("pthread_create writer");
		return 1;
	}

	for (i = 0; i < READERS; i++) {
		if (pthread_create(&readers[i], NULL, reader, (void *)(i + 1)) != 0) {
			perror("pthread_create reader");
			return 1;
		}
	}

	pthread_join(wr, NULL);
	for (i = 0; i < READERS; i++)
		pthread_join(readers[i], NULL);

	printf("главный tid %ld все потоки завершились\n", own_tid());
	return 0;
}
