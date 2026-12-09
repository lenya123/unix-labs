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
	char msg[MSG_SIZE];
	char stamp[32];

	if (mkfifo(FIFO_PATH, 0666) != 0 && errno != EEXIST) {
		perror("mkfifo");
		return 1;
	}

	printf("писатель pid %d открыл %s ждет читателя\n", getpid(), FIFO_PATH);
	fflush(stdout);

	fd = open(FIFO_PATH, O_WRONLY);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	now_string(stamp, sizeof(stamp));
	snprintf(msg, sizeof(msg), "время %s pid %d", stamp, getpid());

	if (write(fd, msg, strlen(msg)) < 0) {
		perror("write");
		close(fd);
		return 1;
	}
	close(fd);

	printf("писатель pid %d отправил %s\n", getpid(), msg);
	return 0;
}
