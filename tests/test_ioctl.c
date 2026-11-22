#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "mymod_ioctl.h"

/* usage: test_ioctl [get|clear|bad] */
int main(int argc, char *argv[])
{
	const char *cmd = (argc > 1) ? argv[1] : "get";
	struct mymod_ioctl_stats st;
	int fd;

	fd = open("/dev/mymod0", O_RDONLY);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	if (strcmp(cmd, "get") == 0) {
		if (ioctl(fd, MYMOD_IOC_GET_STATS, &st) < 0) {
			perror("ioctl GET_STATS");
			close(fd);
			return 1;
		}
		printf("opens=%llu releases=%llu active=%llu read=%llu written=%llu\n",
		       (unsigned long long)st.opens,
		       (unsigned long long)st.releases,
		       (unsigned long long)st.active,
		       (unsigned long long)st.bytes_read,
		       (unsigned long long)st.bytes_written);
	} else if (strcmp(cmd, "clear") == 0) {
		if (ioctl(fd, MYMOD_IOC_CLEAR_STATS) < 0) {
			perror("ioctl CLEAR_STATS");
			close(fd);
			return 1;
		}
		printf("statistics cleared\n");
	} else if (strcmp(cmd, "bad") == 0) {
		/* an unsupported command: expect ENOTTY */
		if (ioctl(fd, 0x1234) < 0)
			perror("ioctl bad command (expected to fail)");
	} else {
		fprintf(stderr, "usage: %s [get|clear|bad]\n", argv[0]);
	}

	close(fd);
	return 0;
}
