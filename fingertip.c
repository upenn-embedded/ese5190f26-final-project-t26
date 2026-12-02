#include <avr/io.h>
#include <stdint.h>
#include "fingertip.h"
#include "extadc.h"

// Temporary
#define FINGER_CONTACT_THRESHOLD 500
static const uint16_t finger_on[5] = {520, 320, 500, 500, 500};
static const uint16_t finger_off[5] = {500, 300, 450, 450, 450};

// ADC channels
static const uint8_t finger_channels[5] = {
    ADC_MUXPOS_AIN1_gc,
    ADC_MUXPOS_AIN2_gc,
    EXTADC_MIDDLE_CH,
    EXTADC_RING_CH,
    EXTADC_PINKY_CH
};

static uint16_t finger_values[5];
static uint8_t finger_contacts[5];

void Fingertip_init(void) {
    // PD1 and PD2 are internal ADC inputs.
    PORTD.DIRCLR = PIN1_bm | PIN2_bm;

    PORTD.PIN1CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN2CTRL = PORT_ISC_INPUT_DISABLE_gc;

    // ADC reference
    VREF.ADC0REF = VREF_REFSEL_VDD_gc;
    
    // prescaler
    ADC0.CTRLC = ADC_PRESC_DIV16_gc;

    // Enable ADC. 12-bit resolution.
    ADC0.CTRLA = ADC_ENABLE_bm | ADC_RESSEL_12BIT_gc;
}


uint16_t Fingertip_read(uint8_t finger) {
    if (finger >= 5) return 0;
    if (finger >= 2) return ExtADC_read(finger_channels[finger]);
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

// Active session: all five FSRs, with hysteresis.
void Fingertip_updateActive(void) {
    for (uint8_t i = 0; i < 5; i++) {
        if (i < 2) Fingertip_read(i); // Discard first conversion after channel change.
        finger_values[i] = Fingertip_read(i);
        finger_contacts[i] = finger_contacts[i] ?
            finger_values[i] > finger_off[i] : finger_values[i] >= finger_on[i];
    }
}

void Fingertip_resetContacts(void) {
    for (uint8_t i = 0; i < 5; i++)
        finger_contacts[i] = 0;
}

uint8_t Fingertip_isReleased(uint8_t finger) {
    Fingertip_read(finger);
    return Fingertip_read(finger) <= finger_off[finger];
}
