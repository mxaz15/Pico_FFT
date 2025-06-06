#include <fft_cal.h>
float f_max = FSAMP;
float f_res = f_max / NSAMP;
float freqs[NSAMP];

//FFT VAR
kiss_fft_scalar fft_in[NSAMP]; // kiss_fft_scalar is a float
kiss_fft_cpx fft_out[NSAMP];
kiss_fftr_cfg cfg_fft = kiss_fftr_alloc(NSAMP,false,0,0);

//Init variables
void int_fft_bens (void)
{
    // calculate frequencies of each bin
    for (int i = 0; i < NSAMP; i++) {freqs[i] = f_res*i;}

}


//Calculate freq

float calc_fft (uint8_t *dma_cap_buf)
{
    // fill fourier transform input while subtracting DC component
    uint64_t sum = 0;
    for (int i=0;i<NSAMP;i++) {sum+=dma_cap_buf[i];}
    float avg = (float)sum/NSAMP;

    for (int i=0;i<NSAMP;i++) {fft_in[i]=(float)dma_cap_buf[i]-avg;}

    // compute fast fourier transform
    kiss_fftr(cfg_fft , fft_in, fft_out);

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
    return max_freq;

}

//PDM FFT
float calc_fft_PDM (int16_t *pdm_cap_buf)
{
    // fill fourier transform input while subtracting DC component
    uint64_t sum = 0;
    for (int i=0;i<NSAMP;i++) {sum+=pdm_cap_buf[i];}
    float avg = (float)sum/NSAMP;

    for (int i=0;i<NSAMP;i++) {fft_in[i]=(float)pdm_cap_buf[i]-avg;}

    // compute fast fourier transform
    kiss_fftr(cfg_fft , fft_in, fft_out);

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
    return max_freq;

}

//PCM FFT
float calc_fft_PCM (uint16_t *pdm_cap_buf)
{
    // fill fourier transform input while subtracting DC component
    uint64_t sum = 0;
    for (int i=0;i<NSAMP;i++) {sum+=pdm_cap_buf[i];}
    float avg = (float)sum/NSAMP;

    for (int i=0;i<NSAMP;i++) {fft_in[i]=(float)pdm_cap_buf[i]-avg;}

    // compute fast fourier transform
    kiss_fftr(cfg_fft , fft_in, fft_out);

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
    return max_freq;

}