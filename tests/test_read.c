#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

/* usage: test_read [offset] */
int main(int argc, char *argv[])
{
	off_t offset = (argc > 1) ? atol(argv[1]) : 0;
	char buf[64];
	ssize_t n, total = 0;
	int fd;

	fd = open("/dev/mymod0", O_RDONLY);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	if (lseek(fd, offset, SEEK_SET) < 0) {
		perror("lseek");
		close(fd);
		return 1;
	}

	printf("data from offset %ld: \"", (long)offset);
	while ((n = read(fd, buf, sizeof(buf))) > 0) {   /* until EOF (0) */
		fwrite(buf, 1, n, stdout);
		total += n;
	}
	printf("\"\n");

	if (n < 0)
		perror("read");
	printf("read %zd bytes total\n", total);

	close(fd);
	return 0;
}
