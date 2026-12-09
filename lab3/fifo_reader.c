#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define FIFO_PATH "/tmp/lab3_fifo"
#define MSG_SIZE 128
#define READER_DELAY 11

static void now_string(char *out, size_t size)
{
	time_t t = time(NULL);
	struct tm tm;

	localtime_r(&t, &tm);
	strftime(out, size, "%H:%M:%S", &tm);
}

int main(void)
{
	int fd;
	char buf[MSG_SIZE];
	char stamp[32];
	ssize_t got;

	if (mkfifo(FIFO_PATH, 0666) != 0 && errno != EEXIST) {
		perror("mkfifo");
		return 1;
	}

	printf("читатель pid %d открыл %s ждет писателя\n", getpid(), FIFO_PATH);
	fflush(stdout);

	fd = open(FIFO_PATH, O_RDONLY);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	printf("читатель pid %d ждет %d сек\n", getpid(), READER_DELAY);
	fflush(stdout);
	sleep(READER_DELAY);

	got = read(fd, buf, sizeof(buf) - 1);
	if (got < 0) {
		perror("read");
		close(fd);
		return 1;
	}
	buf[got] = '\0';
	close(fd);

	now_string(stamp, sizeof(stamp));
	printf("читатель pid %d время %s\n", getpid(), stamp);
	printf("читатель pid %d получил из fifo %s\n", getpid(), buf);
	return 0;
}
