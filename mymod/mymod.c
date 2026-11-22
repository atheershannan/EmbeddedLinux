#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include "mymod_ioctl.h"

#define MYMOD_NAME     "mymod"
#define MYMOD_DEVICE   "mymod0"
#define MYMOD_BUF_SIZE 1024

struct mymod_stats {
	unsigned long opens;          /* total successful opens */
	unsigned long releases;       /* total releases (closes) */
	unsigned long active;         /* currently open */
	unsigned long bytes_read;     /* total bytes read */
	unsigned long bytes_written;  /* total bytes written */
};

/* The device's private data */
struct mymod_data {
	struct cdev cdev;             /* embedded cdev, statically allocated */
	struct mutex lock;            /* protects everything below */
	struct mymod_stats stats;
	char buf[MYMOD_BUF_SIZE];     /* memory buffer */
	size_t data_len;              /* number of valid bytes in buf */
};

static dev_t mymod_dev;
static struct class *mymod_class;
static struct device *mymod_device;
static struct mymod_data mymod_data;

static int mymod_open(struct inode *inode, struct file *filp)
{
	struct mymod_data *data = container_of(inode->i_cdev, struct mymod_data, cdev);

	filp->private_data = data;

	mutex_lock(&data->lock);
	/* "echo text > /dev/mymod0" opens with O_TRUNC: start with an empty buffer */
	if ((filp->f_flags & O_ACCMODE) == O_WRONLY && (filp->f_flags & O_TRUNC))
		data->data_len = 0;
	data->stats.opens++;
	data->stats.active++;
	printk(KERN_ALERT "mymod: open    (opens=%lu, active=%lu)\n",
	       data->stats.opens, data->stats.active);
	mutex_unlock(&data->lock);

	return 0;
}

static int mymod_release(struct inode *inode, struct file *filp)
{
	struct mymod_data *data = filp->private_data;

	mutex_lock(&data->lock);
	data->stats.releases++;
	data->stats.active--;
	printk(KERN_ALERT "mymod: release (releases=%lu, active=%lu)\n",
	       data->stats.releases, data->stats.active);
	mutex_unlock(&data->lock);

	return 0;
}

static ssize_t mymod_read(struct file *filp, char __user *ubuf,
			  size_t count, loff_t *offp)
{
	struct mymod_data *data = filp->private_data;
	ssize_t ret;

	if (mutex_lock_interruptible(&data->lock))
		return -ERESTARTSYS;

	if (*offp >= (loff_t)data->data_len) {    /* end of data: EOF */
		ret = 0;
		goto out;
	}
	if (count > data->data_len - *offp)       /* don't read past the data */
		count = data->data_len - *offp;

	if (copy_to_user(ubuf, data->buf + *offp, count)) {
		ret = -EFAULT;
		goto out;
	}

	*offp += count;
	data->stats.bytes_read += count;
	ret = count;
	printk(KERN_ALERT "mymod: read  %zu bytes, new offset=%lld\n", count, *offp);
out:
	mutex_unlock(&data->lock);
	return ret;
}

static ssize_t mymod_write(struct file *filp, const char __user *ubuf,
			   size_t count, loff_t *offp)
{
	struct mymod_data *data = filp->private_data;
	ssize_t ret;

	if (mutex_lock_interruptible(&data->lock))
		return -ERESTARTSYS;

	if (*offp >= MYMOD_BUF_SIZE) {            /* buffer is full */
		ret = -ENOSPC;
		goto out;
	}
	if (count > MYMOD_BUF_SIZE - *offp)       /* don't write past the buffer */
		count = MYMOD_BUF_SIZE - *offp;

	if (copy_from_user(data->buf + *offp, ubuf, count)) {
		ret = -EFAULT;
		goto out;
	}

	*offp += count;
	if (*offp > (loff_t)data->data_len)
		data->data_len = *offp;
	data->stats.bytes_written += count;
	ret = count;
	printk(KERN_ALERT "mymod: write %zu bytes, new offset=%lld, data_len=%zu\n",
	       count, *offp, data->data_len);
out:
	mutex_unlock(&data->lock);
	return ret;
}

static loff_t mymod_llseek(struct file *filp, loff_t off, int whence)
{
	struct mymod_data *data = filp->private_data;
	loff_t newpos;

	mutex_lock(&data->lock);
	switch (whence) {
	case SEEK_SET:
		newpos = off;
		break;
	case SEEK_CUR:
		newpos = filp->f_pos + off;
		break;
	case SEEK_END:
		newpos = data->data_len + off;
		break;
	default:
		newpos = -EINVAL;
		goto out;
	}

	if (newpos < 0 || newpos > MYMOD_BUF_SIZE)
		newpos = -EINVAL;
	else
		filp->f_pos = newpos;
out:
	mutex_unlock(&data->lock);
	return newpos;
}

static long mymod_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct mymod_data *data = filp->private_data;
	struct mymod_ioctl_stats st;

	if (_IOC_TYPE(cmd) != MYMOD_IOC_MAGIC)    /* not one of our commands */
		return -ENOTTY;

	switch (cmd) {
	case MYMOD_IOC_GET_STATS:
		memset(&st, 0, sizeof(st));
		mutex_lock(&data->lock);
		st.opens         = data->stats.opens;
		st.releases      = data->stats.releases;
		st.active        = data->stats.active;
		st.bytes_read    = data->stats.bytes_read;
		st.bytes_written = data->stats.bytes_written;
		mutex_unlock(&data->lock);

		if (copy_to_user((void __user *)arg, &st, sizeof(st)))
			return -EFAULT;
		printk(KERN_ALERT "mymod: ioctl GET_STATS\n");
		return 0;

	case MYMOD_IOC_CLEAR_STATS:
		mutex_lock(&data->lock);
		data->stats.opens         = 0;
		data->stats.releases      = 0;
		data->stats.bytes_read    = 0;
		data->stats.bytes_written = 0;
		/* "active" is current state, not a statistic: keep it */
		mutex_unlock(&data->lock);
		printk(KERN_ALERT "mymod: ioctl CLEAR_STATS\n");
		return 0;

	default:
		return -ENOTTY;
	}
}

static const struct file_operations mymod_fops = {
	.owner          = THIS_MODULE,
	.open           = mymod_open,
	.release        = mymod_release,
	.read           = mymod_read,
	.write          = mymod_write,
	.llseek         = mymod_llseek,
	.unlocked_ioctl = mymod_ioctl,
};

static int __init mymod_init(void)
{
	int ret;

	mutex_init(&mymod_data.lock);

	ret = alloc_chrdev_region(&mymod_dev, 0, 1, MYMOD_NAME);
	if (ret < 0) {
		printk(KERN_ALERT "mymod: alloc_chrdev_region failed (%d)\n", ret);
		return ret;
	}

	cdev_init(&mymod_data.cdev, &mymod_fops);
	mymod_data.cdev.owner = THIS_MODULE;

	ret = cdev_add(&mymod_data.cdev, mymod_dev, 1);
	if (ret < 0) {
		printk(KERN_ALERT "mymod: cdev_add failed (%d)\n", ret);
		goto err_region;
	}

	mymod_class = class_create(MYMOD_NAME);
	if (IS_ERR(mymod_class)) {
		ret = PTR_ERR(mymod_class);
		printk(KERN_ALERT "mymod: class_create failed (%d)\n", ret);
		goto err_cdev;
	}

	mymod_device = device_create(mymod_class, NULL, mymod_dev, NULL, MYMOD_DEVICE);
	if (IS_ERR(mymod_device)) {
		ret = PTR_ERR(mymod_device);
		printk(KERN_ALERT "mymod: device_create failed (%d)\n", ret);
		goto err_class;
	}

	printk(KERN_ALERT "mymod: registered, major=%d minor=%d, /dev/%s, buffer=%d bytes\n",
	       MAJOR(mymod_dev), MINOR(mymod_dev), MYMOD_DEVICE, MYMOD_BUF_SIZE);
	return 0;

err_class:
	class_destroy(mymod_class);
err_cdev:
	cdev_del(&mymod_data.cdev);
err_region:
	unregister_chrdev_region(mymod_dev, 1);
	return ret;
}

static void __exit mymod_exit(void)
{
	device_destroy(mymod_class, mymod_dev);
	class_destroy(mymod_class);
	cdev_del(&mymod_data.cdev);
	unregister_chrdev_region(mymod_dev, 1);
	printk(KERN_ALERT "mymod: unregistered (opens=%lu, read=%lu bytes, written=%lu bytes)\n",
	       mymod_data.stats.opens, mymod_data.stats.bytes_read,
	       mymod_data.stats.bytes_written);
}

module_init(mymod_init);
module_exit(mymod_exit);

MODULE_LICENSE("GPL");
