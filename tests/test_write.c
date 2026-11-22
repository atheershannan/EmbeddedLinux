#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

/* usage: test_write "text" [offset] */
int main(int argc, char *argv[])
{
	const char *text = (argc > 1) ? argv[1] : "Hello from user space";
	off_t offset = (argc > 2) ? atol(argv[2]) : 0;
	ssize_t n;
	int fd;

	fd = open("/dev/mymod0", O_WRONLY);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	if (lseek(fd, offset, SEEK_SET) < 0) {
		perror("lseek");
		close(fd);
		return 1;
	}

	n = write(fd, text, strlen(text));
	if (n < 0) {
		perror("write");
		close(fd);
		return 1;
	}
	printf("wrote %zd bytes at offset %ld\n", n, (long)offset);

	close(fd);
	return 0;
}
