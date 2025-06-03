#include <dma.h>
// BE CAREFUL: anything over about 9000 here will cause things
// to silently break. The code will compile and upload, but due
// to memory issues nothing will work properly
#define NSAMP 1000
extern uint dma_chan;
extern dma_channel_config dma_cfg;
extern uint8_t dma_cap_buf[NSAMP];


//Init dma function
void iniciar_dma (void);
void sample(uint8_t *dma_capture_buf);