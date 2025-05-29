#include <adc_conf.h>
#include <dma.h>

void iniciar_adc (int gpio_num)
{
    adc_init();
    adc_gpio_init(gpio_num); // Initialize ADC for GPIO26 (channel 0)
}

void iniciar_termometro (void)
{
    adc_init();
    adc_set_temp_sensor_enabled(true);

}

float leer_adc( int channel )
{
    // Read ADC channel and return the voltage value
    adc_select_input(channel);
    uint16_t adc_raw_0 = adc_read();
    float adc_voltage = adc_raw_0 * (3.3f / 4095.0f);
    return adc_voltage;

}

float leer_temp ( int channel)
{
    // Read Temperature Sensor
        adc_select_input(channel);
        uint16_t adc_raw_temp = adc_read();
        float temp_voltage = adc_raw_temp * (3.3f / 4095.0f);
        float temperature = 27 - (temp_voltage - 0.706) / 0.001721;
        return temperature;
}










