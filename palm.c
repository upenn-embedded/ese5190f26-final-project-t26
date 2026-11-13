
#include <avr/io.h>
#include "palm.h"

// Temporary  - NEED TO ADJUST AFTER TESTS
#define PALM_THRESHOLD 500

void Palm_init(void)
{
    // PD0 as input - CAN CHANGE
    PORTD.DIRCLR = PIN0_bm;
    PORTD.PIN0CTRL = PORT_ISC_INPUT_DISABLE_gc;
}

unsigned int Palm_read(void)
{
    // Select PD0 (AIN0) - CAN CHANGE
    ADC0.MUXPOS = ADC_MUXPOS_AIN0_gc;

    ADC0.COMMAND = ADC_STCONV_bm;

    while (!(ADC0.INTFLAGS & ADC_RESRDY_bm));
    ADC0.INTFLAGS = ADC_RESRDY_bm;

    return ADC0.RES;
}
int Palm_pressed(void)
{
    unsigned int palmValue = Palm_read();

    if (palmValue > PALM_THRESHOLD)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}
