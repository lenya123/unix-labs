#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "shm_common.h"

static volatile sig_atomic_t stop;

static void on_signal(int sig)
{
	(void)sig;
	stop = 1;
}

int main(void)
{
	int shm_fd;
	struct shared_data *data;

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	shm_fd = shm_open(SHM_NAME, O_RDONLY, 0666);
	if (shm_fd < 0) {
		fprintf(stderr, "нет shm %s %s\n",
		        SHM_NAME, strerror(errno));
		fprintf(stderr, "сначала запусти передатчик\n");
		return 1;
	}

	data = mmap(NULL, sizeof(*data), PROT_READ, MAP_SHARED, shm_fd, 0);
	if (data == MAP_FAILED) {
		perror("mmap");
		close(shm_fd);
		return 1;
	}
	close(shm_fd);

	while (!stop) {
		time_t t = time(NULL);
		struct tm tm;
		char stamp[32];

		localtime_r(&t, &tm);
		strftime(stamp, sizeof(stamp), "%H:%M:%S", &tm);

		printf("приемник pid %d время %s запись %lu принял %s\n",
		       getpid(), stamp, data->counter, data->message);
		fflush(stdout);
		sleep(1);
	}

	munmap(data, sizeof(*data));
	return 0;
}
