#include <avr/io.h>
#include <stdint.h>
#include "fingertip.h"

// Temporary
#define FINGER_CONTACT_THRESHOLD 500

// ADC channels
static const uint8_t finger_channels[5] = {
    ADC_MUXPOS_AIN1_gc,
    ADC_MUXPOS_AIN2_gc,
    ADC_MUXPOS_AIN3_gc,
    ADC_MUXPOS_AIN4_gc,
    ADC_MUXPOS_AIN5_gc
};

static uint16_t finger_values[5];
static uint8_t finger_contacts[5];

void Fingertip_init(void) {
    // PD1, PD2, PD3, PD4, PD5 are inputs.
    PORTD.DIRCLR = PIN1_bm | PIN2_bm | PIN3_bm | PIN4_bm | PIN5_bm;

    PORTD.PIN1CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN2CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN3CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN4CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN5CTRL = PORT_ISC_INPUT_DISABLE_gc;

    // ADC reference
    VREF.ADC0REF = VREF_REFSEL_VDD_gc;
    
    // prescaler
    ADC0.CTRLC = ADC_PRESC_DIV16_gc;

    // Enable ADC. 12-bit resolution.
    ADC0.CTRLA = ADC_ENABLE_bm | ADC_RESSEL_12BIT_gc;
}


uint16_t Fingertip_read(uint8_t finger) {
    ADC0.MUXPOS = finger_channels[finger];
    ADC0.INTFLAGS = ADC_RESRDY_bm;
    ADC0.COMMAND = ADC_STCONV_bm;

    while (!(ADC0.INTFLAGS & ADC_RESRDY_bm));

    return ADC0.RES;
}


void Fingertip_update(void) {
    for (uint8_t i = 0; i < 5; i++) {
        finger_values[i] = Fingertip_read(i);

        finger_contacts[i] = (finger_values[i] > FINGER_CONTACT_THRESHOLD);
    }
}


uint16_t Fingertip_getValue(uint8_t finger) {
    return finger_values[finger];
}


uint8_t Fingertip_isContact(uint8_t finger) {
    return finger_contacts[finger];
}
