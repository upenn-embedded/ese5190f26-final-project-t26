/*
#include <avr/io.h>
#include "fingertip.h"

void FSR_init(void) {
    DDRC &= ~(1 << DDC0);
    ADMUX = (1 << REFS0);

    // 128 prescaler
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

uint16_t FSR_read(void) {
    // Channel 0
    ADMUX = (ADMUX & 0xF0);

    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));

    return ADC;
}
*/

#include <avr/io.h>
#include <stdint.h>
#include "fingertip.h"

// Temporary
#define FINGER_CONTACT_THRESHOLD 500

// ADC channels
static const uint8_t finger_channels[5] = {
    ADC_MUXPOS_AIN0_gc,
    ADC_MUXPOS_AIN1_gc,
    ADC_MUXPOS_AIN2_gc,
    ADC_MUXPOS_AIN3_gc,
    ADC_MUXPOS_AIN4_gc
};

static uint16_t finger_values[5];
static uint8_t finger_contacts[5];

void FingerSensors_init(void) {
    // PD0, PD1, PD2, PD3, PD4 are inputs.
    PORTD.DIRCLR = PIN0_bm | PIN1_bm | PIN2_bm | PIN3_bm | PIN4_bm;

    PORTD.PIN0CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN1CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN2CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN3CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN4CTRL = PORT_ISC_INPUT_DISABLE_gc;

    // ADC reference and prescaler.
    ADC0.CTRLC = ADC_REFSEL_VDDREF_gc | ADC_PRESC_DIV16_gc;

    // Enable ADC. 12-bit resolution.
    ADC0.CTRLA = ADC_ENABLE_bm | ADC_RESSEL_12BIT_gc;
}


uint16_t FingerSensors_read(uint8_t finger) {
    ADC0.MUXPOS = finger_channels[finger];
    ADC0.INTFLAGS = ADC_RESRDY_bm;
    ADC0.COMMAND = ADC_STCONV_bm;

    while (!(ADC0.INTFLAGS & ADC_RESRDY_bm));

    return ADC0.RES;
}


void FingerSensors_update(void) {
    for (uint8_t i = 0; i < 5; i++) {
        finger_values[i] = FingerSensors_read(i);

        finger_contacts[i] = (finger_values[i] > FINGER_CONTACT_THRESHOLD);
    }
}


uint16_t FingerSensors_getValue(uint8_t finger) {
    return finger_values[finger];
}


uint8_t FingerSensors_isContact(uint8_t finger) {
    return finger_contacts[finger];
}
