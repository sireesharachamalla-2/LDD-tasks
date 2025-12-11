#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/atomic.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/mutex.h>
#include <linux/jiffies.h>
#include <linux/delay.h>
#include <linux/random.h>
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sireesha");
MODULE_DESCRIPTION("Temperature Sensor Driver");
 
#define DEVICE_NAME "tempsensor"
#define CLASS_NAME  "tempclass"
#define ALERT_HISTORY 10
#define DEBOUNCE_MS 200 
// IOCTL commands
#define TEMP_SENSOR_MAGIC 'S'
#define IOCTL_SET_HIGH_THRESHOLD _IOW(TEMP_SENSOR_MAGIC, 1, int)
#define IOCTL_SET_LOW_THRESHOLD  _IOW(TEMP_SENSOR_MAGIC, 2, int)
#define IOCTL_GET_TEMP            _IOR(TEMP_SENSOR_MAGIC, 3, int)
#define IOCTL_GET_ALERT_HISTORY   _IOR(TEMP_SENSOR_MAGIC, 4, int[ALERT_HISTORY])
 
 
struct temp_sensor {
    atomic_t current_temp;    // in milli degrees
    atomic_t high_threshold;
    atomic_t low_threshold;
    atomic_t alert_count;
    wait_queue_head_t alert_queue;
    int alert_history[ALERT_HISTORY];
    int history_index;
    unsigned long last_alert_jiffies;
    struct mutex lock; // protect history and debounce
};
 
static dev_t dev_number;
static struct cdev temp_cdev;
static struct class *temp_class;
static struct device *temp_device;
 
static struct temp_sensor sensor;
 
// Simulate temperature change (in real case, read hardware)
static void simulate_temp(void)
{
    int temp = atomic_read(&sensor.current_temp);
    temp += (get_random_u32() % 500) - 250; // random ±0.25°C
    if (temp < 0) temp = 0;
    if (temp > 100000) temp = 100000; // max 100°C
    atomic_set(&sensor.current_temp, temp);
 
    // Check thresholds
    if ((temp > atomic_read(&sensor.high_threshold) ||
         temp < atomic_read(&sensor.low_threshold))) {
 
        unsigned long now = jiffies;
        mutex_lock(&sensor.lock);
        if (time_before(sensor.last_alert_jiffies + msecs_to_jiffies(DEBOUNCE_MS), now)) {
            sensor.alert_history[sensor.history_index] = temp;
            sensor.history_index = (sensor.history_index + 1) % ALERT_HISTORY;
            atomic_inc(&sensor.alert_count);
            sensor.last_alert_jiffies = now;
            wake_up_interruptible(&sensor.alert_queue);
        }
        mutex_unlock(&sensor.lock);
    }
}
// OPEN
static int driver_open(struct inode *i, struct file *f)
{
    return 0;
}
 
// RELEASE
static int driver_release(struct inode *i, struct file *f)
{
    return 0;
}
static long driver_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
    int value; 
    switch (cmd) {
        case IOCTL_SET_HIGH_THRESHOLD:
            if (copy_from_user(&value, (int __user *)arg, sizeof(int)))
                return -EFAULT;
            atomic_set(&sensor.high_threshold, value);
            break;
        case IOCTL_SET_LOW_THRESHOLD:
            if (copy_from_user(&value, (int __user *)arg, sizeof(int)))
                return -EFAULT;
            atomic_set(&sensor.low_threshold, value);
            break;
        case IOCTL_GET_TEMP:
            value = atomic_read(&sensor.current_temp);
            if (copy_to_user((int __user *)arg, &value, sizeof(int)))
                return -EFAULT;
            break;
        case IOCTL_GET_ALERT_HISTORY:
            mutex_lock(&sensor.lock);
            if (copy_to_user((int __user *)arg, sensor.alert_history, sizeof(sensor.alert_history))) {
                mutex_unlock(&sensor.lock);
                return -EFAULT;
            }
            mutex_unlock(&sensor.lock);
            break;
        default:
            return -EINVAL;
    }
    return 0;
}
static ssize_t driver_read(struct file *f, char __user *buf, size_t count, loff_t *off)
{
    int temp;
    // Wait for alert 
    wait_event_interruptible(sensor.alert_queue,
        atomic_read(&sensor.alert_count) > 0);
 
    temp = atomic_read(&sensor.current_temp);
    atomic_dec(&sensor.alert_count);
 
    if (copy_to_user(buf, &temp, sizeof(int)))
        return -EFAULT;
 
    return sizeof(int);
}
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = driver_open,
    .release = driver_release,
    .unlocked_ioctl = driver_ioctl,
    .read = driver_read,
};
// Simulate temperature changes
static struct timer_list temp_timer;
static void temp_timer_callback(struct timer_list *t)
{
    simulate_temp();
    mod_timer(&temp_timer, jiffies + msecs_to_jiffies(500)); // every 0.5s
}
static int __init temp_init(void)
{
    atomic_set(&sensor.current_temp, 25000);
    atomic_set(&sensor.high_threshold, 70000);
    atomic_set(&sensor.low_threshold, 10000);
    atomic_set(&sensor.alert_count, 0);
    init_waitqueue_head(&sensor.alert_queue);
    sensor.history_index = 0;
    sensor.last_alert_jiffies = 0;
    mutex_init(&sensor.lock);
 
    alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME);
    cdev_init(&temp_cdev, &fops);
    cdev_add(&temp_cdev, dev_number, 1);
 
    temp_class = class_create(CLASS_NAME);
    temp_device = device_create(temp_class, NULL, dev_number, NULL, DEVICE_NAME);
 
    timer_setup(&temp_timer, temp_timer_callback, 0);
    mod_timer(&temp_timer, jiffies + msecs_to_jiffies(500));
 
    printk(KERN_INFO "Temperature  Sensor Loaded\n");
    return 0;
}
static void __exit temp_exit(void)
{
    del_timer_sync(&temp_timer);
    device_destroy(temp_class, dev_number);
    class_destroy(temp_class);
    cdev_del(&temp_cdev);
    unregister_chrdev_region(dev_number, 1);
    printk(KERN_INFO "Temperature Sensor Removed\n");
}
 
module_init(temp_init);
module_exit(temp_exit);