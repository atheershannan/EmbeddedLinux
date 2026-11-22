#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>

#define MYMOD_NAME   "mymod"     /* name in /proc/devices and /sys/class */
#define MYMOD_DEVICE "mymod0"    /* name of the file in /dev */

static dev_t mymod_dev;          /* major + minor, allocated dynamically */
static struct cdev mymod_cdev;   /* statically allocated cdev */
static struct class *mymod_class;
static struct device *mymod_device;

static const struct file_operations mymod_fops = {
	.owner = THIS_MODULE,
};

static int __init mymod_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&mymod_dev, 0, 1, MYMOD_NAME);
	if (ret < 0) {
		printk(KERN_ALERT "mymod: alloc_chrdev_region failed (%d)\n", ret);
		return ret;
	}

	cdev_init(&mymod_cdev, &mymod_fops);
	mymod_cdev.owner = THIS_MODULE;

	ret = cdev_add(&mymod_cdev, mymod_dev, 1);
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
	cdev_del(&mymod_cdev);
err_region:
	unregister_chrdev_region(mymod_dev, 1);
	return ret;
}

static void __exit mymod_exit(void)
{
	device_destroy(mymod_class, mymod_dev);
	class_destroy(mymod_class);
	cdev_del(&mymod_cdev);
	unregister_chrdev_region(mymod_dev, 1);
	printk(KERN_ALERT "mymod: unregistered\n");
}

module_init(mymod_init);
module_exit(mymod_exit);

MODULE_LICENSE("GPL");
