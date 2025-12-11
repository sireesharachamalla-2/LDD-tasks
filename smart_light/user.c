#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
 
 
#define DEVICE_NAME "smartlight"
#define CLASS_NAME  "smartclass"
 
#define SMART_LIGHT_MAGIC 'S'
#define IOCTL_TURN_ON           _IO(SMART_LIGHT_MAGIC, 1)
#define IOCTL_TURN_OFF          _IO(SMART_LIGHT_MAGIC, 2)
#define IOCTL_SET_BRIGHTNESS    _IOW(SMART_LIGHT_MAGIC, 3, int)
#define IOCTL_SET_TEMPERATURE   _IOW(SMART_LIGHT_MAGIC, 4, int)
#define IOCTL_SMOOTH_BRIGHTNESS _IOW(SMART_LIGHT_MAGIC, 5, int)
#define IOCTL_GET_STATE         _IOR(SMART_LIGHT_MAGIC, 6, struct light_state_user)
struct light_state_user {
    int brightness;
    int temperature;
    int is_on;
};
static void print_menu(void)
{
    printf("\n    smart light application   \n");
    printf("1.Light ON\n");
    printf("2.Light OFF\n");
    printf("3.Adjust Brightness\n");
    printf("4.Adjust Temperature\n");
    printf("5.Smooth Brightness Transition\n");
    printf("6.Get Current State\n");
    printf("0.Exit\n");
    printf("Select: ");
}
int main()
{
    int fd = open("/dev/smartlight", O_RDWR);
    if (fd < 0) {
        perror("Failed to open /dev/smartlight");
        return 1;
    }
    int choice, value;
    while (1)
    {
        print_menu();
        scanf("%d", &choice);
        switch (choice)
        {
            case 1:
                ioctl(fd, IOCTL_TURN_ON);
                break;
            case 2:
                ioctl(fd, IOCTL_TURN_OFF);
                break;
            case 3:
                printf("enter brightness (0-100): ");
                scanf("%d", &value);
                ioctl(fd, IOCTL_SET_BRIGHTNESS, &value);
                break;
            case 4:
                printf("enter temperature (2000-6500): ");
                scanf("%d", &value);
                ioctl(fd, IOCTL_SET_TEMPERATURE, &value);
                break;
            case 5:
                printf("enter target brightness: ");
                scanf("%d", &value);
                ioctl(fd, IOCTL_SMOOTH_BRIGHTNESS, &value);
                break;
            case 6: {
                struct light_state_user s;
                ioctl(fd, IOCTL_GET_STATE, &s);
                printf("\n--- device status ---\n");
                printf("brightness  : %d\n", s.brightness);
                printf("temperature : %d\n", s.temperature);
                printf("Power State : %s\n", s.is_on ? "ON" : "OFF");
                break;
            }
            case 0:
                close(fd);
		return 0; 
            default:
                printf("Invalid choice!\n");
        }
    }
}