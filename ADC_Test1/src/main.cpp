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
#include <sensor.hpp>
//DEBUG
//#define DEBUG
//#define DEB_FFT
//#define DEB_FREQ
//#define DEB_DMA
//#define DEB_RESULT
//CCONTROL VAR
#define TIME_OUT_ON   5000       //How many time the output will be activated. 
#define DMA_VAL_MIN   65        //Minumium acptable value of ADC
#define FREQ_MIN      400      //Frequency  to be detected
#define FREQ_MAX      1000    //Frequency to be detected
#define X_CONT_MIN    2      //The frequency must be present at least X_CONT_MIN
#define X_TIME_MIN    400   //Reapete the test each 400ms
#define X_CONT_TEST   30   //How many times the test is reapeted

//STATES
#define STATE_0 0
#define STATE_1 1
#define STATE_2 2
#define STATE_3 3
#define STATE_4 4
//SENSORS
#define SENSOR_HIGH 1
#define SENSOR_LOW  0
// ADC'S MACRO
#define ADC0_CHANNEL 0
#define ADC0_PIN 26
#define CLK_MIC_PIN 20

//SAMPLES MACRO
#define CLOCK_DIV 960

//PDM_MACRO
#define PDM_ZISE_BUF 1000
#define PDM_RATE 8000
//GPIO MACROS
#define GPIO_PASS 18
#define GPIO_NG 17
#define GPIO_SENSOR 16
#define GPIO_TESTEANDO 9
#define GPIO_ESPERANDO 8
#define GPIO_OUT 1
#define GPIO_IN 0
#define GPIO_HIGH 1
#define GPIO_LOW 0

//FFT_VAR
float prom_dma = 0;
float fft_result = 0;
uint8_t f_min_cont = 0;
uint8_t f_max_cont=0;
bool pass = false;
bool ng = false;
int testos_cnt = 0;
//State control machine
int state_control = STATE_3;
int sensor_state = 0;   //Store the last sensor state to launch the test
int tv_n_detected = 0; //
int test_on = false;      //Flag to know if the test is active

//Delay variables
int time_now = 0;
int delayMS = 5000;
int last_time_retest = 0;  //
int time_off_output = 0; //Time counter to turn off outpus relay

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
  gpio_initialize(GPIO_TESTEANDO,GPIO_OUT);
  gpio_initialize(GPIO_ESPERANDO,GPIO_OUT);
  gpio_initialize(GPIO_SENSOR,GPIO_IN);

}

// the loop routine runs over and over again forever:
void loop() 
{

   //STATE MACHINE CONTROL
   switch (state_control)
   {
  //STATE_0: WAITNG AND READING SENSOR
  case STATE_0:
  //check if it´s time to turn output off
  time_now = millis();
  if(time_now > time_off_output + TIME_OUT_ON )
  {
    gpio_write(GPIO_PASS, GPIO_LOW);
    gpio_write(GPIO_NG, GPIO_LOW);
  }
  //Read sensor
  sensor_state = SensorFallingEdge (GPIO_SENSOR);
  if (sensor_state == SENSOR_HIGH && test_on == false )
  {
    //If a TV was detected move to STATE1

    state_control = STATE_1;
    #ifdef DEBUG
    Serial.println("To S1...");
    #endif
    
  }
  else
  {
    state_control = STATE_0;
  }  
  break;

  //STATE_1: Normalice and prepare for a new test
  case STATE_1:
  //Normalice output before start a new test.
  gpio_write(GPIO_PASS, GPIO_LOW);          //Turn Pass Relay OFF
  gpio_write(GPIO_NG, GPIO_LOW);           //Turn NG Relay OFF
  gpio_write(GPIO_ESPERANDO, GPIO_LOW);   //Turn Waiting LED OFF
  gpio_write(GPIO_TESTEANDO, GPIO_HIGH); //Turn Testing LED ON
  test_on = true;                       //Flag that indicate the test was started.    
  state_control = STATE_2;
  #ifdef DEBUG
  Serial.println("To S2...");
  #endif
  break;

   //STATE2: Lunch the teste, verify Amplitud (Using DMA) and frequency (Using FFT)
    case STATE_2:
   
    //Start to clock the time
    //The signal must be present at least X_CONT_MIN during X_TIME_MIN

    time_now = millis();    
    while (time_now > last_time_retest + X_TIME_MIN)
    {

        last_time_retest = millis();

        #ifdef DEBUG
        Serial.println("Iniciando test...");
        #endif
        
        sample(dma_cap_buf);
        fft_result = calc_fft(dma_cap_buf);
        prom_dma = calcularPromedio( dma_cap_buf, NSAMP );
        testos_cnt ++; //testing registers.

        //Debug DMA
        #ifdef DEB_DMA
        Serial.print("DMA: ");
        Serial.println(prom_dma);
        sleep_ms(10);
        #endif
        
        if (prom_dma > DMA_VAL_MIN )
        {
          //Check if maximium and minumium frequency are present
          if(fft_result == FREQ_MIN){ f_min_cont++;}
          if(fft_result == FREQ_MAX){ f_max_cont++;}
        
        }
        //Debug FFT counter
        #ifdef DEB_FFT
        Serial.println("F_C");
        Serial.println(f_min_cont);
        Serial.println(f_max_cont);
        sleep_ms(10);
        #endif

        //Debug FFT Freq
        #ifdef DEB_FREQ
        Serial.print("F: ");
        Serial.println(fft_result);
        sleep_ms(10);
        #endif
       
        
    
    }

    // Check if bouth frequency were detected
        if(f_min_cont > X_CONT_MIN && f_max_cont > X_CONT_MIN)
        {
          pass = true;
          f_max_cont = 0;
          f_min_cont = 0;
          
        }
        else
        {
          pass = false;
        }
        
    //Check if the counter register achive the max value the test wil be finished
    
    tv_n_detected = SensorRisingEdge(GPIO_SENSOR); //Check if a television is in front of the sensor
    //if( testos_cnt > X_CONT_TEST || pass == true || tv_n_detected == 1  )
    if( pass == true || tv_n_detected == 1  )
    
    {
        //Reset variables, move to state 3 and wait for an other test
        testos_cnt = 0;
        f_max_cont = 0;
        f_min_cont = 0;
        state_control = STATE_3;
        test_on = false;
        #ifdef DEBUG
        Serial.println("To S3...");
        #endif
      
      }else{
        // Keep in state 2 and test again
        state_control = STATE_2;
      }



    break;

    //STATE_3 : Once the test is finiched,  the output states are changed.
    case STATE_3:

      if(pass == true ){
      //Debug print PASS
      #ifdef DEB_RESULT
      Serial.println("Resultado: PASS");
      #endif
      //Turn on PASS GPIO
      gpio_write(GPIO_PASS,GPIO_HIGH);
      }else{
      //Debug print NG
      #ifdef DEB_RESULT
      Serial.println("Resultado: NG");
      #endif
      //Turn on NG GPIO
      gpio_write(GPIO_NG, GPIO_HIGH);
      #ifdef DEB_RESULT
      Serial.println("Resultado: NG");
      #endif
      }
      time_off_output = millis();
      state_control = STATE_4;
      #ifdef DEBUG
      Serial.println("To S4...");
      sleep_ms(100);
      #endif

    break;

   //STATE4: Once the teste it finiched, the output are normaliced.
   case STATE_4:
   //Turn "TESTEANDO_LED" off
   //Turn "ESPERANDO_LED" on
   gpio_write(GPIO_TESTEANDO, GPIO_LOW);
   gpio_write(GPIO_ESPERANDO, GPIO_HIGH);
   state_control = STATE_0;
   #ifdef DEBUG
   Serial.println("To S0...");
   sleep_ms(100);
   #endif

   break;

  default:
  //Default try to return to the state 0
  gpio_write(GPIO_TESTEANDO, GPIO_HIGH);
  gpio_write(GPIO_ESPERANDO, GPIO_HIGH);
  sleep_ms(200);
  gpio_write(GPIO_TESTEANDO,GPIO_LOW);  
  sleep_ms(50);
  gpio_write(GPIO_ESPERANDO,GPIO_LOW);
  state_control = STATE_0;
  break;

  }

  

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