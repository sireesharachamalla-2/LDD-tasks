#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/atomic.h>
#include <linux/delay.h>
#include <linux/ioctl.h>
MODULE_LICENSE("GPL");
MODULE_AUTHOR("sireesha");
MODULE_DESCRIPTION("Smart Light Controller");
#define DEVICE_NAME "smartlight"
#define CLASS_NAME  "smartclass"
#define SMART_LIGHT_MAGIC 'S'
#define IOCTL_TURN_ON           _IO(SMART_LIGHT_MAGIC, 1)
#define IOCTL_TURN_OFF          _IO(SMART_LIGHT_MAGIC, 2)
#define IOCTL_SET_BRIGHTNESS    _IOW(SMART_LIGHT_MAGIC, 3, int)
#define IOCTL_SET_TEMPERATURE   _IOW(SMART_LIGHT_MAGIC, 4, int)
#define IOCTL_SMOOTH_BRIGHTNESS _IOW(SMART_LIGHT_MAGIC, 5, int)
#define IOCTL_GET_STATE         _IOR(SMART_LIGHT_MAGIC, 6, struct light_state_user)

/* Structure shared with user space */
struct light_state_user {
    int brightness;
    int temperature;
    int is_on;
};
static dev_t dev_number;
static struct cdev smart_cdev;
static struct class *smart_class;
static struct device *smart_device;
struct light_state {
    atomic_t brightness;     // 0 - 100
    atomic_t temperature;    // 2000 - 6500
    atomic_t is_on;          // 0 / 1
    atomic_t active_users;   //random 0-500
};
static struct light_state bulb;
static int driver_open(struct inode *i, struct file *f)
{
    atomic_inc(&bulb.active_users);
    return 0;
}
static int driver_release(struct inode *i, struct file *f)
{
    atomic_dec(&bulb.active_users);
    return 0;
}
static long driver_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
    int value;
    struct light_state_user user;
    switch (cmd)
    {
        case IOCTL_TURN_ON:
            atomic_set(&bulb.is_on, 1);
            break;
        case IOCTL_TURN_OFF:
            atomic_set(&bulb.is_on, 0);
            break;
        case IOCTL_SET_BRIGHTNESS:
            if (copy_from_user(&value, (int __user *)arg, sizeof(int)))
                return -EFAULT;
            if (value < 0) value = 0;
            if (value > 100) value = 100;
            atomic_set(&bulb.brightness, value);
            break;
        case IOCTL_SET_TEMPERATURE:
            if (copy_from_user(&value, (int __user *)arg, sizeof(int)))
                return -EFAULT;
            if (value < 2000) value = 2000;
            if (value > 6500) value = 6500;
            atomic_set(&bulb.temperature, value);
            break;
        case IOCTL_SMOOTH_BRIGHTNESS:
        {
	    int curr,i;
            if (copy_from_user(&value, (int __user *)arg, sizeof(int)))
                return -EFAULT;
            if (value < 0) value = 0;
            if (value > 100) value = 100;
            curr = atomic_read(&bulb.brightness);
            if (current < value) {
                int i;
                for (i = curr; i <= value; i++) {
                    atomic_set(&bulb.brightness, i);
                    msleep(10);
                }
            }
	    else 
	    {
                int i;
                for (i = curr; i >= value; i--) {
                    atomic_set(&bulb.brightness, i);
                    msleep(10);
                }
            }
        }
        break;
        case IOCTL_GET_STATE:
            user.brightness = atomic_read(&bulb.brightness);
            user.temperature = atomic_read(&bulb.temperature);
            user.is_on = atomic_read(&bulb.is_on);
            if (copy_to_user((void __user *)arg, &user, sizeof(user)))
                return -EFAULT;
            break;
        default:
            return -EINVAL;
    }
    return 0;
}
/* File operations */
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = driver_open,
    .release = driver_release,
    .unlocked_ioctl = driver_ioctl,
};
static int __init smart_init(void)
{
    atomic_set(&bulb.brightness, 0);
    atomic_set(&bulb.temperature, 3000);
    atomic_set(&bulb.is_on, 0);
    atomic_set(&bulb.active_users, 0);
    alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME);
    cdev_init(&smart_cdev, &fops);
    cdev_add(&smart_cdev, dev_number, 1);
    smart_class = class_create(CLASS_NAME);
    smart_device = device_create(smart_class, NULL, dev_number, NULL, DEVICE_NAME);
    printk(KERN_INFO "Smart Light Loaded\n");
    return 0;
}
static void __exit smart_exit(void)
{
    device_destroy(smart_class, dev_number);
    class_destroy(smart_class);
    cdev_del(&smart_cdev);
    unregister_chrdev_region(dev_number, 1);
    printk(KERN_INFO "Smart Light Removed\n");
}
module_init(smart_init);
module_exit(smart_exit);