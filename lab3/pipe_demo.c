#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MSG_SIZE 128
#define CHILD_DELAY 6

static void now_string(char *out, size_t size)
{
	time_t t = time(NULL);
	struct tm tm;

	localtime_r(&t, &tm);
	strftime(out, size, "%H:%M:%S", &tm);
}

int main(void)
{
	int fd[2];
	pid_t pid;
	char msg[MSG_SIZE];
	char stamp[32];

	if (pipe(fd) != 0) {
		perror("pipe");
		return 1;
	}

	pid = fork();
	if (pid < 0) {
		perror("fork");
		return 1;
	}

	if (pid == 0) {
		char buf[MSG_SIZE];
		ssize_t got;

		close(fd[1]);

		printf("ребенок pid %d ждет %d сек потом читает\n",
		       getpid(), CHILD_DELAY);
		fflush(stdout);
		sleep(CHILD_DELAY);

		got = read(fd[0], buf, sizeof(buf) - 1);
		if (got < 0) {
			perror("read");
			close(fd[0]);
			return 1;
		}
		buf[got] = '\0';
		close(fd[0]);

		now_string(stamp, sizeof(stamp));
		printf("ребенок pid %d время %s\n", getpid(), stamp);
		printf("ребенок pid %d получил из pipe %s\n", getpid(), buf);
		return 0;
	}

	close(fd[0]);

	now_string(stamp, sizeof(stamp));
	snprintf(msg, sizeof(msg), "время %s pid %d", stamp, getpid());

	if (write(fd[1], msg, strlen(msg)) < 0) {
		perror("write");
		close(fd[1]);
		return 1;
	}
	close(fd[1]);

	printf("родитель pid %d отправил %s\n", getpid(), msg);
	fflush(stdout);

	while (wait(NULL) < 0) {
		if (errno == EINTR)
			continue;
		perror("wait");
		return 1;
	}

	return 0;
}
