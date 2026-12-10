/**
 * @file ram_char_driver.c
 * @brief BeagleBone Black Virtual RAM Character Device Driver (/dev/bbb_ramdev)
 * @details Implements a complete Linux character driver backed by an internal kernel memory buffer.
 *          Demonstrates dynamic major/minor allocation (alloc_chrdev_region), automatic /dev node
 *          creation via udev (class_create & device_create), and safe userspace memory exchange
 *          (copy_to_user & copy_from_user) protected by a kernel mutex.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("S. Sherifred Singh");
MODULE_DESCRIPTION("Virtual RAM Character Driver for BeagleBone Black");
MODULE_VERSION("1.0");

#define DEVICE_NAME         "bbb_ramdev"
#define CLASS_NAME          "bbb_ram_class"
#define RAM_BUF_SIZE        4096

static dev_t s_dev_num;
static struct cdev s_ram_cdev;
static struct class *s_ram_class = NULL;
static struct device *s_ram_device = NULL;

static char *s_ram_buffer = NULL;
static size_t s_data_size = 0;
static DEFINE_MUTEX(s_ram_mutex);

static int dev_open(struct inode *inodep, struct file *filep)
{
    pr_info("bbb_ramdev: Device opened successfully\n");
    return 0;
}

static int dev_release(struct inode *inodep, struct file *filep)
{
    pr_info("bbb_ramdev: Device closed\n");
    return 0;
}

static ssize_t dev_read(struct file *filep, char __user *buffer, size_t len, loff_t *offset)
{
    ssize_t bytes_to_copy;
    ssize_t not_copied;

    mutex_lock(&s_ram_mutex);

    if (*offset >= s_data_size) {
        mutex_unlock(&s_ram_mutex);
        return 0; /* EOF */
    }

    bytes_to_copy = min(len, (size_t)(s_data_size - *offset));

    not_copied = copy_to_user(buffer, s_ram_buffer + *offset, bytes_to_copy);
    if (not_copied) {
        mutex_unlock(&s_ram_mutex);
        pr_err("bbb_ramdev: copy_to_user failed (%zd bytes not copied)\n", not_copied);
        return -EFAULT;
    }

    *offset += (bytes_to_copy - not_copied);
    mutex_unlock(&s_ram_mutex);

    pr_info("bbb_ramdev: Read %zd bytes (Current offset: %lld)\n", bytes_to_copy - not_copied, *offset);
    return bytes_to_copy - not_copied;
}

static ssize_t dev_write(struct file *filep, const char __user *buffer, size_t len, loff_t *offset)
{
    ssize_t bytes_to_copy;
    ssize_t not_copied;

    mutex_lock(&s_ram_mutex);

    if (*offset >= RAM_BUF_SIZE) {
        mutex_unlock(&s_ram_mutex);
        return -ENOSPC;
    }

    bytes_to_copy = min(len, (size_t)(RAM_BUF_SIZE - *offset));

    not_copied = copy_from_user(s_ram_buffer + *offset, buffer, bytes_to_copy);
    if (not_copied) {
        mutex_unlock(&s_ram_mutex);
        pr_err("bbb_ramdev: copy_from_user failed\n");
        return -EFAULT;
    }

    *offset += (bytes_to_copy - not_copied);
    if (*offset > s_data_size) {
        s_data_size = *offset;
    }

    mutex_unlock(&s_ram_mutex);

    pr_info("bbb_ramdev: Written %zd bytes (Total stored: %zu bytes)\n",
            bytes_to_copy - not_copied, s_data_size);
    return bytes_to_copy - not_copied;
}

static const struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = dev_open,
    .release = dev_release,
    .read    = dev_read,
    .write   = dev_write,
};

static int __init ram_char_init(void)
{
    int ret;

    pr_info("bbb_ramdev: Initializing virtual RAM character driver...\n");

    /* 1. Allocate 4 KB memory buffer in kernel heap */
    s_ram_buffer = kzalloc(RAM_BUF_SIZE, GFP_KERNEL);
    if (!s_ram_buffer) {
        pr_err("bbb_ramdev: Failed to allocate kernel buffer\n");
        return -ENOMEM;
    }

    /* 2. Dynamically allocate Major/Minor numbers */
    ret = alloc_chrdev_region(&s_dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("bbb_ramdev: alloc_chrdev_region failed (%d)\n", ret);
        kfree(s_ram_buffer);
        return ret;
    }

    /* 3. Initialize and add character device */
    cdev_init(&s_ram_cdev, &fops);
    s_ram_cdev.owner = THIS_MODULE;

    ret = cdev_add(&s_ram_cdev, s_dev_num, 1);
    if (ret < 0) {
        pr_err("bbb_ramdev: cdev_add failed (%d)\n", ret);
        unregister_chrdev_region(s_dev_num, 1);
        kfree(s_ram_buffer);
        return ret;
    }

    /* 4. Create sysfs device class */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    s_ram_class = class_create(CLASS_NAME);
#else
    s_ram_class = class_create(THIS_MODULE, CLASS_NAME);
#endif
    if (IS_ERR(s_ram_class)) {
        pr_err("bbb_ramdev: Failed to register device class\n");
        cdev_del(&s_ram_cdev);
        unregister_chrdev_region(s_dev_num, 1);
        kfree(s_ram_buffer);
        return PTR_ERR(s_ram_class);
    }

    /* 5. Create device node under /dev/ (e.g. /dev/bbb_ramdev) */
    s_ram_device = device_create(s_ram_class, NULL, s_dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(s_ram_device)) {
        pr_err("bbb_ramdev: Failed to create device /dev/%s\n", DEVICE_NAME);
        class_destroy(s_ram_class);
        cdev_del(&s_ram_cdev);
        unregister_chrdev_region(s_dev_num, 1);
        kfree(s_ram_buffer);
        return PTR_ERR(s_ram_device);
    }

    pr_info("============================================================\n");
    pr_info("bbb_ramdev: Driver registered. Major: %d, Minor: %d\n",
            MAJOR(s_dev_num), MINOR(s_dev_num));
    pr_info("bbb_ramdev: Device node created: /dev/%s (Buffer: %d bytes)\n",
            DEVICE_NAME, RAM_BUF_SIZE);
    pr_info("============================================================\n");
    return 0;
}

static void __exit ram_char_exit(void)
{
    device_destroy(s_ram_class, s_dev_num);
    class_destroy(s_ram_class);
    cdev_del(&s_ram_cdev);
    unregister_chrdev_region(s_dev_num, 1);
    kfree(s_ram_buffer);
    pr_info("bbb_ramdev: Driver unloaded cleanly.\n");
}

module_init(ram_char_init);
module_exit(ram_char_exit);
