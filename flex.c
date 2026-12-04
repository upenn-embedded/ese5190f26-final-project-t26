#include <stdint.h>
#include <avr/io.h>
#include "flex.h"
#include "extadc.h"


static uint16_t flex_results[FLEX_COUNT];

void FlexAdcInit(void){

    VREF.ADC0REF  = VREF_REFSEL_VDD_gc;
    ADC0.CTRLC    = ADC_PRESC_DIV16_gc; 
    ADC0.SAMPCTRL = 10;
    ADC0.CTRLA    = ADC_RESSEL_12BIT_gc | ADC_ENABLE_bm;
}


// Set up the input pins and ADC.
void FlexInit(void){

    FLEX_PORT.DIRCLR = INDEX_FLEX;

    FLEX_PORT.PIN7CTRL = PORT_ISC_INPUT_DISABLE_gc;
    ADC0.SAMPCTRL = 10;
}


uint16_t FlexRead(uint8_t sensor){

    ADC0.MUXPOS  = sensor;

    uint16_t result = 0;
    for (uint8_t i = 0; i < 2; i++) {
        ADC0.INTFLAGS = ADC_RESRDY_bm;
        ADC0.COMMAND = ADC_STCONV_bm;
        while ( !(ADC0.INTFLAGS & ADC_RESRDY_bm) );  
        result = ADC0.RES;
    }
    return result;
}

uint16_t FlexGetRaw(uint8_t sensor){

    if (sensor >= FLEX_COUNT)
        return 0;

    return flex_results[sensor];
}

void FlexUpdateAll(void){

    flex_results[0] = ExtADC_read(EXTADC_THUMB_FLEX_CH);
    flex_results[1] = FlexRead(ADC_MUXPOS_AIN7_gc);
    flex_results[2] = ExtADC_read(EXTADC_MIDDLE_FLEX_CH);
    flex_results[3] = ExtADC_read(EXTADC_RING_FLEX_CH);
    flex_results[4] = ExtADC_read(EXTADC_PINKY_FLEX_CH);
}

// (0 = straight, 1000 = fully bent)
uint16_t FlexGetBend(uint8_t sensor){

    if (sensor >= FLEX_COUNT)
        return 0;

    uint16_t value = flex_results[sensor];

    if (value <= FLEX_STRAIGHT_RAW)
        return 0;

    if (value >= FLEX_BENT_RAW)
        return 1000;

    uint16_t bend = (uint32_t)(value - FLEX_STRAIGHT_RAW) * 1000 / (FLEX_BENT_RAW - FLEX_STRAIGHT_RAW);

    return bend;
}
