#include <Arduino.h>
#include <adc_conf.h>
#include <stdio.h>
#include <dma.h>
#include <adc.h>
#include <gpio_api.h>
#include "kiss_fftr.h"
#include <pwd.h>
#include <dma_conf.h>

//SAMPLES MACRO
#define CLOCK_DIV 960
#define FSAMP 50000
// Channel 0 is GPIO26
#define CAPTURE_CHANNEL 0
#define LED_PIN 25

// BE CAREFUL: anything over about 9000 here will cause things
// to silently break. The code will compile and upload, but due
// to memory issues nothing will work properly
//#define NSAMP 1000

// globals dma and sample variables
//dma_channel_config cfg;
//uint dma_chan;
float freqs[NSAMP];

//Sample function
//void sample(uint8_t *capture_buf);

//Buffer
//uint8_t dma_cap_buf[NSAMP];

//FFT VAR
kiss_fft_scalar fft_in[NSAMP]; // kiss_fft_scalar is a float
kiss_fft_cpx fft_out[NSAMP];
kiss_fftr_cfg cfg_k = kiss_fftr_alloc(NSAMP,false,0,0);


 // Assuming a custom pico_fft library
#define LED_MATRIZ 25
#define BUZZER 22
#define CHANNEL_TEMP 4
#define ADC0_CHANNEL 0
#define ADC1_CHANNEL 1
#define ADC1_PIN 27
#define ADC0_PIN 26
#define CLK_MIC_PIN 20
float temperature;
float adc0_val;
float adc1_val;
int time_now = 0;
int delayMS = 2000;
int time_refresh = 0;





// the setup routine runs once when you press reset:
void setup() {

  // Iniciar puerto serie
  Serial.begin(9600);
  Serial.print("HOLA");
  iniciar_adc_fifo(ADC0_PIN,ADC0_CHANNEL,CLOCK_DIV);
  sleep_ms(1000);
  iniciar_dma();

  /*
  // Set up the DMA to start transferring data as soon as it appears in FIFO
    uint dma_chan = dma_claim_unused_channel(true);
    cfg = dma_channel_get_default_config(dma_chan);

    // Reading from constant address, writing to incrementing byte addresses
    channel_config_set_transfer_data_size(&cfg, DMA_SIZE_8);
    channel_config_set_read_increment(&cfg, false);
    channel_config_set_write_increment(&cfg, true);

    // Pace transfers based on availability of ADC samples
    channel_config_set_dreq(&cfg, DREQ_ADC);

    */

    // calculate frequencies of each bin
    float f_max = FSAMP;
    float f_res = f_max / NSAMP;
    for (int i = 0; i < NSAMP; i++) {freqs[i] = f_res*i;}

  

    //PWM config
    //Gpio como pwm
    gpio_set_function(CLK_MIC_PIN,GPIO_FUNC_PWM);
    //Ciclo de pwm
    uint slice_num = pwm_gpio_to_slice_num(CLK_MIC_PIN);
    //Configurar
    pwm_config conf_pwm = pwm_get_default_config();
    //Clk div
    pwm_config_set_clkdiv(&conf_pwm, 4.f);
    pwm_init(slice_num,PWM_CHAN_A,&conf_pwm, true);
    //Ciclo de trabajo
    pwm_set_chan_level(slice_num, PWM_CHAN_A,32767);


}

// the loop routine runs over and over again forever:
void loop() {

  sample(dma_cap_buf);
  /*
  
  
  //Meter dentro de una funcion
  adc_fifo_drain();
  adc_run(false);
      
  dma_channel_configure(dma_chan, &dma_cfg,
			dma_cap_buf,    // dst
			&adc_hw->fifo,  // src
			NSAMP,          // transfer count
			true            // start immediately
			);

  //gpio_put(LED_PIN, 1);
  adc_run(true);
  dma_channel_wait_for_finish_blocking(dma_chan);
  //gpio_put(LED_PIN, 0);

  */

  
    // fill fourier transform input while subtracting DC component
    uint64_t sum = 0;
    for (int i=0;i<NSAMP;i++) {sum+=dma_cap_buf[i];}
    float avg = (float)sum/NSAMP;

    for (int i=0;i<NSAMP;i++) {fft_in[i]=(float)dma_cap_buf[i]-avg;}

    // compute fast fourier transform
    kiss_fftr(cfg_k , fft_in, fft_out);
    
    // compute power and calculate max freq component
    float max_power = 0;
    int max_idx = 0;
    // any frequency bin over NSAMP/2 is aliased (nyquist sampling theorum)
    for (int i = 0; i < NSAMP/2; i++) 
    {
      float power = fft_out[i].r*fft_out[i].r+fft_out[i].i*fft_out[i].i;
      if (power>max_power) {
	    max_power=power;
	    max_idx = i;
      }
    }

    float max_freq = freqs[max_idx];


  time_now = millis();
  if(time_now - time_refresh > delayMS )
  {
  time_refresh = time_now;
  
  //Uncomment to print
  for(int i=0; i<NSAMP; i++)
  {
    //Serial.print(dma_cap_buf[i]);
    Serial.print("Freq:");
    Serial.println(max_freq);
  }
  }




}

/*
//Obtener NSAMP a un frec FSAMP
  void sample(uint8_t *capture_buf) {
  adc_fifo_drain();
  adc_run(false);
      
  dma_channel_configure(dma_chan, &cfg,
			capture_buf,    // dst
			&adc_hw->fifo,  // src
			NSAMP,          // transfer count
			true            // start immediately
			);

  //gpio_put(LED_PIN, 1);
  adc_run(true);
  dma_channel_wait_for_finish_blocking(dma_chan);
  //gpio_put(LED_PIN, 0);
}*/

