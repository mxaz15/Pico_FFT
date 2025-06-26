#include <gpio_conf.h>

void gpio_initialize(int gpio_pin, int gpio_dir)
{
    pinMode(gpio_pin,gpio_dir);

}

void gpio_write(int pin, int state){
    digitalWrite(pin, state);
}

int gpio_read(int pin)
{
    return (int) digitalRead(pin);
}