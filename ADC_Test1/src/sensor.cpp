
#include <sensor.hpp>
#include <gpio_conf.h>
int last_state = 0;

int Sensor_sm(int gpio)
{
    //Return 1 when a falling adge is detected
    if(last_state == 1 && gpio_read(gpio) == 0 )
    {
        last_state = gpio_read(gpio); 
        return 1;

    }
        last_state = gpio_read(gpio);
        return 0;
}