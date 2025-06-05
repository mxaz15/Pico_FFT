#include "kiss_fftr.h"
#include <dma_conf.h>
#define FSAMP 50000

extern float f_max;
extern float f_res;
extern float freqs[NSAMP];
//Init buffer bens
void int_fft_bens (void);
//Calculate fft
float calc_fft (uint8_t *dma_cap_buf);
float calc_fft_PDM (int16_t *pdm_cap_buf);
float calc_fft_PCM (uint16_t *pdm_cap_buf);

//FFT VAR
extern kiss_fft_scalar fft_in[NSAMP]; // kiss_fft_scalar is a float
extern kiss_fft_cpx fft_out[NSAMP];
extern kiss_fftr_cfg cfg_fft;