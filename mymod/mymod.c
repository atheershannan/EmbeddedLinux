#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/mutex.h>

#define MYMOD_NAME   "mymod"
#define MYMOD_DEVICE "mymod0"

struct mymod_stats {
	unsigned long opens;     /* total successful opens */
	unsigned long releases;  /* total releases (closes) */
	unsigned long active;    /* currently open */
};

/* The device's private data */
struct mymod_data {
	struct cdev cdev;            /* embedded cdev, statically allocated */
	struct mutex lock;           /* protects stats */
	struct mymod_stats stats;
};

static dev_t mymod_dev;
static struct class *mymod_class;
static struct device *mymod_device;
static struct mymod_data mymod_data;

static int mymod_open(struct inode *inode, struct file *filp)
{
	struct mymod_data *data = container_of(inode->i_cdev, struct mymod_data, cdev);

	filp->private_data = data;   /* used by all other file operations */

	mutex_lock(&data->lock);
	data->stats.opens++;
	data->stats.active++;
	printk(KERN_ALERT "mymod: open    (opens=%lu, releases=%lu, active=%lu)\n",
	       data->stats.opens, data->stats.releases, data->stats.active);
	mutex_unlock(&data->lock);

	return 0;
}

static int mymod_release(struct inode *inode, struct file *filp)
{
	struct mymod_data *data = filp->private_data;

	mutex_lock(&data->lock);
	data->stats.releases++;
	data->stats.active--;
	printk(KERN_ALERT "mymod: release (opens=%lu, releases=%lu, active=%lu)\n",
	       data->stats.opens, data->stats.releases, data->stats.active);
	mutex_unlock(&data->lock);

	return 0;
}

static const struct file_operations mymod_fops = {
	.owner   = THIS_MODULE,
	.open    = mymod_open,
	.release = mymod_release,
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

	printk(KERN_ALERT "mymod: registered, major=%d minor=%d, /dev/%s\n",
	       MAJOR(mymod_dev), MINOR(mymod_dev), MYMOD_DEVICE);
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
	printk(KERN_ALERT "mymod: unregistered (total opens=%lu, releases=%lu)\n",
	       mymod_data.stats.opens, mymod_data.stats.releases);
}

module_init(mymod_init);
module_exit(mymod_exit);

MODULE_LICENSE("GPL");
