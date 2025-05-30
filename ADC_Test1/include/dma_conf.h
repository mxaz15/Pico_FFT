#include <dma.h>
#define NSAMP 1000
extern uint dma_chan;
extern dma_channel_config dma_cfg;
extern uint8_t dma_cap_buf[NSAMP];


//Init dma function
void iniciar_dma (void);
 void sample(uint8_t *dma_capture_buf);