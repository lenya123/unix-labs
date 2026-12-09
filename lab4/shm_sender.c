#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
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

static int take_lock(void)
{
	int fd = open(LOCK_PATH, O_CREAT | O_RDWR, 0666);

	if (fd < 0) {
		perror("open lock");
		return -1;
	}

	if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
		if (errno == EWOULDBLOCK)
			fprintf(stderr,
			        "передатчик уже запущен второй не нужен\n");
		else
			perror("flock");
		close(fd);
		return -1;
	}

	return fd;
}

int main(void)
{
	int lock_fd;
	int shm_fd;
	struct shared_data *data;
	unsigned long n = 0;

	lock_fd = take_lock();
	if (lock_fd < 0)
		return 1;

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
	if (shm_fd < 0) {
		perror("shm_open");
		return 1;
	}

	if (ftruncate(shm_fd, sizeof(struct shared_data)) != 0) {
		perror("ftruncate");
		close(shm_fd);
		return 1;
	}

	data = mmap(NULL, sizeof(*data), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
	if (data == MAP_FAILED) {
		perror("mmap");
		close(shm_fd);
		return 1;
	}
	close(shm_fd);

	printf("передатчик pid %d пишет в shm %s\n", getpid(), SHM_NAME);
	fflush(stdout);

	while (!stop) {
		time_t t = time(NULL);
		struct tm tm;
		char stamp[32];

		localtime_r(&t, &tm);
		strftime(stamp, sizeof(stamp), "%H:%M:%S", &tm);

		snprintf(data->message, sizeof(data->message),
		         "время %s pid %d", stamp, getpid());
		data->counter = ++n;

		printf("передатчик pid %d запись %lu: %s\n", getpid(), n, data->message);
		fflush(stdout);
		sleep(1);
	}

	printf("передатчик pid %d выходит чистит shm\n", getpid());
	munmap(data, sizeof(*data));
	shm_unlink(SHM_NAME);
	close(lock_fd);
	unlink(LOCK_PATH);
	return 0;
}
