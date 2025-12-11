#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdlib.h>
 
#define DEVICE "/dev/tempsensor"
 
#define TEMP_SENSOR_MAGIC 'T'
#define IOCTL_SET_HIGH_THRESHOLD _IOW(TEMP_SENSOR_MAGIC, 1, int)
#define IOCTL_SET_LOW_THRESHOLD  _IOW(TEMP_SENSOR_MAGIC, 2, int)
#define IOCTL_GET_TEMP            _IOR(TEMP_SENSOR_MAGIC, 3, int)
#define IOCTL_GET_ALERT_HISTORY   _IOR(TEMP_SENSOR_MAGIC, 4, int[10])
 
int main()
{
    int fd = open(DEVICE, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        return 1;
    }
 
    int choice, value;
    int history[10];
 
    while (1) {
        printf("\n1. High Threshold\n2.  Low Threshold\n3. Get current temperature\n");
        printf("4. read Blocking Alert\n5. Get Alert \n0. Exit\nSelect: ");
        scanf("%d", &choice);
 
        switch(choice)
 {
            case 1:
                printf("enter high threshold °C: ");
                scanf("%d", &value);
                ioctl(fd, IOCTL_SET_HIGH_THRESHOLD, &value);
                break; 
            case 2:
                printf("enter lower threshold °C: ");
                scanf("%d", &value);
                ioctl(fd, IOCTL_SET_LOW_THRESHOLD, &value);
                break;
            case 3:
                ioctl(fd, IOCTL_GET_TEMP, &value);
                printf("current temp: %d °C\n", value);
                break;
            case 4:
                read(fd, &value, sizeof(int));
                printf("ALERT! temp: %d °C\n", value);
                break;
            case 5:
                ioctl(fd, IOCTL_GET_ALERT_HISTORY, history);
                printf("Last Alerts: ");
                for (int i=0;i<10;i++)
                    printf("%d ", history[i]);
                printf("\n");
                break;
            case 0:
                close(fd);
                exit(0);
            default:
                printf("Invalid input\n");
        }
    }
    return 0;
}