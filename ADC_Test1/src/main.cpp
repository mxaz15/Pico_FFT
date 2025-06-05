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

//Delay variables
int time_now = 0;
int delayMS = 2000;
int time_refresh = 0;
//PDM_MACRO
#define PDM_ZISE_BUF 1000
#define PDM_RATE 8000

// variables
int16_t sample_buffer[PDM_ZISE_BUF];

// callback functions
void on_pdm_samples_ready();
//PDM_BUF
int samples_read = 0;
// the setup routine runs once when you press reset:
void setup() {
  //Initialize ADC
  iniciar_adc_fifo(ADC0_PIN,ADC0_CHANNEL,CLOCK_DIV);
  sleep_ms(100);
  //Initialize DMA
  iniciar_dma();
  sleep_ms(100);
  //Initialize FFT
  int_fft_bens();
  sleep_ms(100);

}

// the loop routine runs over and over again forever:
void loop() 
{

  sample(dma_cap_buf);
  float f_result_adc = calc_fft(dma_cap_buf);
  
  //Actual time to wait and print
  time_now = millis();
  if(time_now - time_refresh > delayMS )
  {
    //Last time register
    time_refresh = time_now;
    //Print
    Serial.print("Freq:");
    Serial.println(f_result_adc);
  
  }


}


void on_pdm_samples_ready()
{
  // Callback from library when all the samples in the library
  // internal sample buffer are ready for reading.
  // Read new samples into local buffer.
  samples_read = pdm_microphone_read(sample_buffer, PDM_ZISE_BUF);
}