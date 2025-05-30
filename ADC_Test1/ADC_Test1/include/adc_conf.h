     #include <stdlib.h>
     #include "hardware/adc.h"

     /*Function define*/
     void iniciar_adc(int gpio_num);
     void iniciar_termometro (void);
     float leer_adc( int channel );
     float leer_temp ( int channel);
     void iniciar_adc_fifo (int gpio, int channel, int clk_div);

