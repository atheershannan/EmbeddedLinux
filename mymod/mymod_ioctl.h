#ifndef MYMOD_IOCTL_H
#define MYMOD_IOCTL_H

#include <linux/ioctl.h>
#include <linux/types.h>

/* Statistics returned by MYMOD_IOC_GET_STATS */
struct mymod_ioctl_stats {
	__u64 opens;
	__u64 releases;
	__u64 active;
	__u64 bytes_read;
	__u64 bytes_written;
};

#define MYMOD_IOC_MAGIC        'M'
#define MYMOD_IOC_GET_STATS    _IOR(MYMOD_IOC_MAGIC, 1, struct mymod_ioctl_stats)
#define MYMOD_IOC_CLEAR_STATS  _IO(MYMOD_IOC_MAGIC, 2)

#endif /* MYMOD_IOCTL_H */
