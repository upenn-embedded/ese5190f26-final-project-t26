
#include <avr/io.h>
#include "fsr.h"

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
