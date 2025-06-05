#include <Arduino.h>
#include <cmath>     // For std::sqrt

// Your custom library headers
#include <adc_conf.h>
#include <stdio.h>
#include <dma.h>
#include <adc.h>
#include <gpio_api.h>
#include <pwd.h> // Potentially remove if not explicitly used
#include <dma_conf.h>
#include <fft_cal.h>
#include "hardware/gpio.h" // Potentially remove if not explicitly used
#include <pdm_microphone.h>
#include <OpenPDM2PCM/OpenPDMFilter.h>

// --- PDM FILTER MACROS ---
#define FILT_FS         24000     // Desired PCM output sample rate (Hz)
#define FILT_DECIMATOR  40        // Decimation factor (raw PDM bits per PCM sample)
#define FILT_HP_HZ      50.0f     // High-pass filter cutoff frequency
#define PCM_MIC_GAIN    64        // Mic gain for OpenPDMFilter (64 is unity gain, 0dB)

// --- ADC'S MACRO ---
#define ADC0_CHANNEL 0
#define ADC0_PIN 26
// CLK_MIC_PIN seems unused now.

// --- SAMPLES MACRO ---
#define CLOCK_DIV 960

// --- PDM MIC MACROS ---
// PDM_ZISE_BUF is the size of the raw PDM buffer in 16-bit words
// (e.g., if it's 1000 words, that's 16000 raw PDM bits)
#define PDM_RAW_BUFFER_SIZE_WORDS 1000
// PDM_RATE: This looks like it's interpreted as the PDM clock speed or base sample rate by your custom driver.
// If it's used for actual PDM clock speed, then PDM_CLOCK_FREQ / FILT_DECIMATOR = FILT_FS
// e.g., 8000 * 40 = 320kHz. This is a very low PDM clock frequency for 24kHz PCM.
// Most PDM mics run at MHz clock speeds. Let's assume PDM_RATE is the *raw PDM sample rate* in your driver,
// which is actually PDM_CLOCK_FREQ.
// So, PDM_CLOCK_FREQ = FILT_FS * FILT_DECIMATOR = 24000 * 40 = 960,000 Hz (0.96 MHz)
// This is a plausible PDM clock speed for a microphone.
// So, PDM_RATE should correspond to the actual PDM clock frequency.
// If PDM_RATE is intended as the *PCM sample rate*, then `FILT_FS` and `PDM_RATE` should be the same.
// Let's assume PDM_RATE is the actual PDM clock.
#define PDM_MIC_CLOCK_HZ  960000 // Actual PDM clock frequency (FILT_FS * FILT_DECIMATOR)

// --- PCM MACROS ---
// The number of 16-bit PCM samples produced for PDM_RAW_BUFFER_SIZE_WORDS
#define PCM_OUTPUT_BUFFER_SIZE_SAMPLES (PDM_RAW_BUFFER_SIZE_WORDS * 16 / FILT_DECIMATOR)
#define PCM_ZISE_BUF PCM_OUTPUT_BUFFER_SIZE_SAMPLES // Renaming for clarity


// --- Delay variables ---
int time_now = 0;
int delayMS = 2000;
int time_refresh = 0;

// --- PDM CONFIG (for your custom pdm_microphone driver) ---
const struct pdm_microphone_config config = {
  .gpio_data = 20,
  .gpio_clk = 21,
  .pio = pio0,
  .pio_sm = 0,
  // .sample_rate should be the PDM clock frequency (Hz)
  // Ensure your pdm_microphone_init uses this correctly for PIO setup
  .sample_rate = PDM_MIC_CLOCK_HZ, // Use the calculated PDM clock freq
  .sample_buffer_size = PDM_RAW_BUFFER_SIZE_WORDS,
};

// --- PDM Buffers ---
// `sample_buffer` holds the raw PDM data (16-bit words, each containing 16 PDM bits)
uint16_t sample_buffer[PDM_RAW_BUFFER_SIZE_WORDS];

// --- PCM Buffers ---
// *** IMPORTANT: Change pcm_sample_buffer to int16_t ***
int16_t pcm_sample_buffer[PCM_ZISE_BUF];


// --- Callback functions ---
void on_pdm_samples_ready(); // This will now also perform the PDM to PCM conversion
// void on_pdm_to_pcm_ready(); // This function is now removed and its logic moved
float calculate_mean(int16_t* values, int count);
float normalized_rms(int16_t* values, int count);
float pcm_calculate_mean(int16_t* values, int count); // Update to int16_t
float pcm_normalized_rms(int16_t* values, int count); // Update to int16_t


// --- Global for samples read from PDM microphone ---
// This tracks how many 16-bit words of raw PDM data were read
int samples_read_raw_pdm = 0;


// --- PDM to PCM filter instance ---
TPDMFilter_InitStruct pdmFilterStruct;


// --- setup routine runs once when you press reset ---
void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 5000);
  Serial.println("Starting Pico PDM & ADC Example...");

  // --- Initialize PDM Filter Parameters (for OpenPDMFilter) ---
  pdmFilterStruct.HP_HZ = FILT_HP_HZ;           // High-pass filter cutoff frequency
  pdmFilterStruct.Fs = FILT_FS;                 // Desired PCM output sample rate (Hz)
  pdmFilterStruct.Decimation = FILT_DECIMATOR;  // Decimation factor
  pdmFilterStruct.LP_HZ = pdmFilterStruct.Fs / 2.0f; // Nyquist frequency (Fs/2)
  pdmFilterStruct.In_MicChannels = 1;           // Mono input
  pdmFilterStruct.Out_MicChannels = 1;          // Mono output
  pdmFilterStruct.MaxVolume = 127;              // Max volume

  // Initialize PDM Filter
  Open_PDM_Filter_Init(&pdmFilterStruct);

  // --- Initialize and start the PDM microphone ---
  pdm_microphone_init(&config);
  // Set the callback to be called when raw PDM samples are ready
  pdm_microphone_set_samples_ready_handler(on_pdm_samples_ready);
  pdm_microphone_start();

  Serial.println("PDM Microphone initialized.");

  // --- Initialize ADC and DMA ---
  iniciar_adc_fifo(ADC0_PIN, ADC0_CHANNEL, CLOCK_DIV);
  sleep_ms(1000);
  iniciar_dma();
  int_fft_bens(); // Initialize FFT for ADC data

  Serial.println("ADC and DMA initialized. Ready for processing.");
}


// --- loop routine runs over and over again forever ---
void loop() {
  // Process ADC data
  // Assuming NSAMP and dma_cap_buf are defined elsewhere in your project
  sample(dma_cap_buf);
  float f_result_adc = calc_fft(dma_cap_buf);

  // on_pdm_to_pcm_ready() is no longer called here as conversion happens in callback.

  float f_result_pcm = 0.0f; // Initialize to avoid using uninitialized value

  // Only calculate FFT on PCM data if new samples were just processed
  // and the buffer is ready.
  // This check prevents calculating FFT on old or incomplete data.
  // The 'samples_read_raw_pdm' variable (now a global flag) will be reset
  // in the PDM callback after conversion, indicating new PCM data is ready.
  if (samples_read_raw_pdm > 0) { // This flag indicates new PCM data was just produced
      f_result_pcm = calc_fft(pcm_sample_buffer);
      // You could reset samples_read_raw_pdm here if you want FFT only on the newest block
      // samples_read_raw_pdm = 0;
  }


  time_now = millis();
  if (time_now - time_refresh > delayMS) {
    time_refresh = time_now;

    /* --- FFT ADC PRINT --- */
    /*
    Serial.print("ADC Freq:");
    Serial.println(f_result_adc);
    */

    /* --- FFT PCM PRINT --- */
    Serial.print("PCM Freq:");
    Serial.println(f_result_pcm); // Will print 0.0 if no new samples in this interval

    /* --- PCM RMS Print --- */
    // RMS is calculated on the *converted PCM* data.
    // It's probably better to calculate RMS in the callback and store it,
    // or calculate it here on the pcm_sample_buffer which is updated in the callback.
    // Ensure you're not using samples_read_raw_pdm here for count, use PCM_ZISE_BUF or actual PCM samples produced.
    float pcm_mag = pcm_normalized_rms(pcm_sample_buffer, PCM_ZISE_BUF);
    Serial.print("PCM_Mag: ");
    Serial.println(pcm_mag);


    /* --- Raw PCM Values Print (for Serial Plotter) --- */
    /*
    Serial.println("--- PCM Samples ---");
    for (int i = 0; i < PCM_ZISE_BUF; i++) {
      Serial.println(pcm_sample_buffer[i]);
    }
    */
  }
}


// --- Callback from your custom PDM microphone library ---
// This function is called when raw PDM samples are available from the microphone.
void on_pdm_samples_ready() {
  // Read the raw PDM data into our buffer
  // `pdm_microphone_read` should return the number of 16-bit words read.
  samples_read_raw_pdm = pdm_microphone_read(sample_buffer, PDM_RAW_BUFFER_SIZE_WORDS);

  if (samples_read_raw_pdm > 0) {
    // Perform PDM to PCM conversion immediately after reading raw PDM data
    // Ensure the input buffer size for Open_PDM_Filter_128 matches
    // the number of 16-bit words actually read by pdm_microphone_read.
    // NOTE: If your FILT_DECIMATOR is 40, you should use a generic filter function,
    // not Open_PDM_Filter_128. Open_PDM_Filter_64/128 are for fixed decimation.
    // It's likely that if FILT_DECIMATOR is variable, you'd use a different OpenPDMFilter API,
    // or this version is only for fixed decimation factors.
    // Assuming your library actually supports 40x decimation with Open_PDM_Filter_64/128,
    // or you have a custom compiled one.
    // If FILT_DECIMATOR is 40, and you use Open_PDM_Filter_128, it will assume 128x decimation.
    // THIS IS A MAJOR POTENTIAL MISTAKE.
    // YOU SHOULD USE Open_PDM_Filter_Init's Decimation parameter if the filter supports it.
    // THE OpenPDMFilter.h YOU PROVIDED ONLY HAS Open_PDM_Filter_64 AND Open_PDM_Filter_128.
    // IF YOU NEED 40x DECIMATION, THIS LIBRARY IS NOT THE RIGHT FIT OR YOU NEED A DIFFERENT FUNCTION.

    // Let's stick with Open_PDM_Filter_64 for now, but be aware of this DECIMATION MISMATCH.
    // If your desired decimation is 40, and the library only has 64/128,
    // then the output sample rate will be different than FILT_FS.
    Open_PDM_Filter_64( // Using 64 for demonstration, but this is the problem area for 40x decimation
      (uint8_t*)sample_buffer,
      (uint16_t*)pcm_sample_buffer, // Cast to uint16_t* for output (it produces int16_t internally)
      PCM_MIC_GAIN,                 // Mic gain (64 for 0dB)
      &pdmFilterStruct              // Pass the address of your filter struct
    );

    // After conversion, samples_read_raw_pdm still reflects the raw PDM read.
    // You might want a flag like `new_pcm_data_available = true;` here if you need to know
    // if `pcm_sample_buffer` has been updated since the last loop iteration.
  }
}

// Function to calculate the mean of values (now for int16_t PCM)
float calculate_mean(int16_t* values, int count) {
  long sum_val = 0;
  for (int i = 0; i < count; ++i) {
    sum_val += values[i];
  }
  return static_cast<float>(sum_val) / count;
}

// Function to calculate normalized RMS (now for int16_t PCM)
float normalized_rms(int16_t* values, int count) {
  if (count == 0) return 0.0f;
  float mean = calculate_mean(values, count);
  double samples_sum_sq = 0.0;
  for (int i = 0; i < count; ++i) {
    float sample = static_cast<float>(values[i]) - mean;
    samples_sum_sq += static_cast<double>(sample) * sample;
  }
  return static_cast<float>(std::sqrt(samples_sum_sq / count));
}

// Renamed these to match the int16_t type of pcm_sample_buffer
float pcm_calculate_mean(int16_t* values, int count) {
  long sum_val = 0;
  for (int i = 0; i < count; ++i) {
    sum_val += values[i];
  }
  return static_cast<float>(sum_val) / count;
}

float pcm_normalized_rms(int16_t* values, int count) {
  if (count == 0) return 0.0f;
  float mean = pcm_calculate_mean(values, count);
  double samples_sum_sq = 0.0;
  for (int i = 0; i < count; ++i) {
    float sample = static_cast<float>(values[i]) - mean;
    samples_sum_sq += static_cast<double>(sample) * sample;
  }
  return static_cast<float>(std::sqrt(samples_sum_sq / count));
}