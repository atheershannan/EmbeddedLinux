#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
	const char *path = (argc > 1) ? argv[1] : "/dev/mymod0";
	int fd1, fd2;

	fd1 = open(path, O_RDWR);
	if (fd1 < 0) {
		perror("open #1");
		return 1;
	}
	printf("opened %s, fd1=%d\n", path, fd1);

	fd2 = open(path, O_RDWR);
	if (fd2 < 0) {
		perror("open #2");
		close(fd1);
		return 1;
	}
	printf("opened %s, fd2=%d\n", path, fd2);

	close(fd1);
	printf("closed fd1\n");
	close(fd2);
	printf("closed fd2\n");

	return 0;
}
