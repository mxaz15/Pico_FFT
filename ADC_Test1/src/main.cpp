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
#include <gpio_conf.h>
//CCONTROL VAR
#define DMA_VAL_MIN 50
#define FREQ_MIN 400
#define FREQ_MAX 1000
#define X_CONT_MIN 10
#define X_TIME_MIN 3000
float fft_result=0;
uint8_t f_min_cont=0;
uint8_t f_max_cont=0;
bool pass = false;
bool ng = false;


// ADC'S MACRO
#define ADC0_CHANNEL 0
#define ADC0_PIN 26
#define CLK_MIC_PIN 20

//SAMPLES MACRO
#define CLOCK_DIV 960

//Delay variables
int time_now = 0;
int delayMS = 5000;
int time_refresh = 0;
//PDM_MACRO
#define PDM_ZISE_BUF 1000
#define PDM_RATE 8000
//GPIO MACROS
#define GPIO_PASS 18
#define GPIO_NG 17
#define GPIO_OUT 1
#define GPIO_IN 0
#define GPIO_HIGH 1
#define GPIO_LOW 0
// variables
int16_t sample_buffer[PDM_ZISE_BUF];

// callback functions
void on_pdm_samples_ready();
float calcularPromedio(uint8_t* arr, int size);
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
  //Initialize gpio
  gpio_initialize(GPIO_PASS,GPIO_OUT);
  gpio_initialize(GPIO_NG,GPIO_OUT);

}

// the loop routine runs over and over again forever:
void loop() 
{

   //Testing code

  //Start to clock the time
  //The signal must be present at least X_CONT_MIN during X_TIME_MIN
  Serial.println("Iniciando test...");
  time_now = millis();
  time_refresh = time_now;
  while (time_now - time_refresh < X_TIME_MIN)
  {
      sample(dma_cap_buf);
      fft_result = calc_fft(dma_cap_buf);
      float prom_dma = calcularPromedio( dma_cap_buf, NSAMP );
      if (prom_dma > DMA_VAL_MIN )
      {
        //Check if maximium and minumium frequency are present 
        if(fft_result == FREQ_MIN){ f_min_cont++;}
        if(fft_result == FREQ_MAX){ f_max_cont++;}
        //Serial.println(f_max_cont);
        //sleep_ms(1000);
      
      }

      
      time_now = millis();

  
  }

      if(f_max_cont > X_CONT_MIN && f_min_cont > X_CONT_MIN)
      {
        pass = true;
        f_max_cont = 0;
        
      }else{ pass = false; }
  
  if(pass == true ){
   gpio_write(GPIO_PASS,GPIO_HIGH);
    sleep_ms(5000);
    gpio_write(GPIO_PASS,GPIO_LOW);
    Serial.println("Resultado: PASS");
  }else{
    gpio_write(GPIO_NG, GPIO_HIGH);
    sleep_ms(5000);
    gpio_write(GPIO_PASS,GPIO_LOW);
    Serial.println("Resultado: NG");
  }



  /*
  //Actual time to wait and print
  time_now = millis();
  if(time_now - time_refresh > delayMS )
  {
    //Last time register
    time_refresh = time_now;
    //Print
    //Serial.print("Freq:");
    //Serial.println(f_result_adc);

 
  
  }
    */


}


void on_pdm_samples_ready()
{
  // Callback from library when all the samples in the library
  // internal sample buffer are ready for reading.
  // Read new samples into local buffer.
  samples_read = pdm_microphone_read(sample_buffer, PDM_ZISE_BUF);
}

float calcularPromedio(uint8_t* arr, int size) {
    if (arr == nullptr || size == 0) {
        return 0.0;
    }
    
    float suma = 0.0;
    for (int i = 0; i < size; ++i) {
        suma += arr[i];
    }
    
    return suma / size;
}