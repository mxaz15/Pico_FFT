#include <dma_conf.h>
#include <adc_conf.h>

uint dma_chan;
dma_channel_config dma_cfg;
uint8_t dma_cap_buf[NSAMP];


//Init DMA function

void iniciar_dma(void)
{
    // Set up the DMA to start transferring data as soon as it appears in FIFO
    dma_chan = dma_claim_unused_channel(true);
    dma_cfg = dma_channel_get_default_config(dma_chan);

    // Reading from constant address, writing to incrementing byte addresses
    channel_config_set_transfer_data_size(&dma_cfg, DMA_SIZE_8);
    channel_config_set_read_increment(&dma_cfg, false);
    channel_config_set_write_increment(&dma_cfg, true);
    // Pace transfers based on availability of ADC samples
    channel_config_set_dreq(&dma_cfg, DREQ_ADC);

}

//Obtener NSAMP a un frec FSAMP
  void sample(uint8_t *capture_buf) {
  adc_fifo_drain();
  adc_run(false);
      
  dma_channel_configure(dma_chan, &dma_cfg,
			capture_buf,    // dst
			&adc_hw->fifo,  // src
			NSAMP,          // transfer count
			true            // start immediately
			);

  //gpio_put(LED_PIN, 1);
  adc_run(true);
  dma_channel_wait_for_finish_blocking(dma_chan);
  //gpio_put(LED_PIN, 0);
}