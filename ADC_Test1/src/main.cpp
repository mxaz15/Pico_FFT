#include <Arduino.h>
#include <adc_conf.h>
#include <stdio.h>
#include <dma.h>
#include <adc.h>
#include <gpio_api.h>
#include <pwd.h>
#include <dma_conf.h>
#include <fft_cal.h>
#include "hardware/gpio.h"
#include <pdm_microphone.h>


// ADC'S MACRO
#define ADC0_CHANNEL 0
#define ADC0_PIN 26
#define CLK_MIC_PIN 20

//SAMPLES MACRO
#define CLOCK_DIV 960

//PDM_MACRO
#define PDM_ZISE_BUF 1000
#define PDM_RATE 8000


//Delay variables
int time_now = 0;
int delayMS = 2000;
int time_refresh = 0;

//PDM CONFIG

// configuration
const struct pdm_microphone_config config = {
  .gpio_data = 20,
  .gpio_clk = 21,
  .pio = pio0,
  .pio_sm = 0,
  .sample_rate = PDM_RATE,
  .sample_buffer_size = PDM_ZISE_BUF,
};

// variables
int16_t sample_buffer[PDM_ZISE_BUF];

// callback functions
void on_pdm_samples_ready();
void on_usb_microphone_tx_ready();
float calculate_mean(int16_t* values, int count);
float normalized_rms(int16_t* values,  int count);
//PDM_BUF
int samples_read = 0;
// the setup routine runs once when you press reset:
void setup() {

// initialize and start the PDM microphone
  pdm_microphone_init(&config);
  pdm_microphone_set_samples_ready_handler(on_pdm_samples_ready);
  pdm_microphone_start();

  iniciar_adc_fifo(ADC0_PIN,ADC0_CHANNEL,CLOCK_DIV);
  sleep_ms(1000);
  iniciar_dma();
  int_fft_bens();

}

// the loop routine runs over and over again forever:
void loop() 
{

  sample(dma_cap_buf);
  float f_result_adc = calc_fft(dma_cap_buf);
  float f_result_pdm = calc_fft_PDM(sample_buffer);

  time_now = millis();
  if(time_now - time_refresh > delayMS )
  {
  time_refresh = time_now;

  /* ---DMA PRINT--- */
  /*
  for(int i=0; i<NSAMP; i++)
  {
    //Serial.print(dma_cap_buf[i]);

  }*/

  /* ---FFT ADC PRINT--- */
  /*
  Serial.print("Freq:");
  Serial.println(f_result_adc);
  */

  /* ---FFT PDM PRINT--- */
  /*
  Serial.print("Freq:");
  Serial.println(f_result_pdm);
  */
  


  /*---PDM PRINT --- */
  
  //RMS
  // store and clear the samples read from the callback
  if (samples_read > 0) {
        float magnitude = normalized_rms(sample_buffer, samples_read);
       Serial.print("Magnitude: ");
       Serial.println(magnitude);
    } else {
        Serial.print("Warning: No samples read.\n");
    }


/*
//Values
  int sample_count = samples_read;
  samples_read = 0;
        
  // loop through any new collected samples
  for (int i = 0; i < sample_count; i++) {
    Serial.print("MIC:");
    Serial.println(sample_buffer[i]);
    sleep_ms(10);
  }
*/

  }




}


void on_pdm_samples_ready()
{
  // Callback from library when all the samples in the library
  // internal sample buffer are ready for reading.
  // Read new samples into local buffer.
  samples_read = pdm_microphone_read(sample_buffer, PDM_ZISE_BUF);
}

// Function to calculate the mean of values
float calculate_mean(int16_t* values, int count) {
    long sum_val = 0;
    for (int i = 0; i < count; ++i) {
        sum_val += values[i];
    }
    return (float)(sum_val) / count;
}

// Function to calculate normalized RMS
float normalized_rms(int16_t* values,  int count) {
    float minbuf = calculate_mean(values, count);
    float samples_sum_sq = 0.0f;
    for (int i = 0; i < count; ++i) {
        float sample = static_cast<float>(values[i] - minbuf);
        samples_sum_sq += sample * sample;
    }
    return std::sqrt(samples_sum_sq / count);
}
