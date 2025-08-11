
#include <sensor.hpp>
#include <gpio_conf.h>
int last_state_fall = 0;
int last_state_rise = 0;
//Falling edge detection
int SensorFallingEdge(int gpio)
{
    //Return 1 when a falling adge is detected
    if(last_state_fall == 1 && gpio_read(gpio) == 0 )
    {
        last_state_fall = gpio_read(gpio); 
        return 1;

    }
        last_state_fall = gpio_read(gpio);
        return 0;
}

//Rising Edege detection

int SensorRisingEdge(int gpio)
{
    if(last_state_rise == 0 && gpio_read(gpio) == 1)
    {   //Return 1 when a rising edge is detected
        last_state_rise = gpio_read(gpio);
        return 1;
    }
    last_state_rise = gpio_read(gpio);
    return 0 ;
}