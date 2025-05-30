#include <adc_conf.h>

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


void iniciar_adc_fifo (int gpio, int channel, int clk_div)
{
    adc_init();
    adc_gpio_init(gpio);
    adc_select_input(channel);
    adc_fifo_setup(
		 true,    // Write each completed conversion to the sample FIFO
		 true,    // Enable DMA data request (DREQ)
		 1,       // DREQ (and IRQ) asserted when at least 1 sample present
		 false,   // We won't see the ERR bit because of 8 bit reads; disable.
		 true     // Shift each sample to 8 bits when pushing to FIFO
		 );

  // set sample rate
  adc_set_clkdiv(clk_div);
}










