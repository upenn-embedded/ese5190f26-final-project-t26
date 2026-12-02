
#include <avr/io.h>
#include "palm.h"

// Temporary  - NEED TO ADJUST AFTER TESTS
#define PALM_THRESHOLD 500
#define PALM_OFF 450
static uint16_t palm_value;
static uint8_t palm_contact;

void Palm_init(void)
{
    // PD0 as input - CAN CHANGE
    PORTD.DIRCLR = PIN0_bm;
    PORTD.PIN0CTRL = PORT_ISC_INPUT_DISABLE_gc;
    palm_contact = 0;
}

uint16_t Palm_read(void)
{
    // Select PD0 (AIN0) - CAN CHANGE
    ADC0.MUXPOS = ADC_MUXPOS_AIN0_gc;

    ADC0.INTFLAGS = ADC_RESRDY_bm;
    ADC0.COMMAND = ADC_STCONV_bm;

    while (!(ADC0.INTFLAGS & ADC_RESRDY_bm));
    ADC0.INTFLAGS = ADC_RESRDY_bm;

    return ADC0.RES;
}
void Palm_update(void)
{
    Palm_read(); // Discard first conversion after channel change.
    palm_value = Palm_read();
    palm_contact = palm_contact ? palm_value > PALM_OFF : palm_value >= PALM_THRESHOLD;
}

uint16_t Palm_getValue(void)
{
    return palm_value;
}

uint8_t Palm_isContact(void)
{
    return palm_contact;
}
