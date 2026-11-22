#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>

#define MYMOD_NAME "mymod"

static dev_t mymod_dev;          /* major + minor, allocated dynamically */
static struct cdev mymod_cdev;   /* statically allocated cdev */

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
		unregister_chrdev_region(mymod_dev, 1);
		return ret;
	}

	printk(KERN_ALERT "mymod: registered, major=%d minor=%d\n",
	       MAJOR(mymod_dev), MINOR(mymod_dev));
	return 0;
}

static void __exit mymod_exit(void)
{
	cdev_del(&mymod_cdev);
	unregister_chrdev_region(mymod_dev, 1);
	printk(KERN_ALERT "mymod: unregistered\n");
}

module_init(mymod_init);
module_exit(mymod_exit);

MODULE_LICENSE("GPL");
