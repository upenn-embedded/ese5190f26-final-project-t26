#include <stdint.h>
#include <avr/io.h>
#include "flex.h"


// [AIN1,AIN5] -> [PD1,PD5]
static const uint8_t fingers[FLEX_COUNT] = {
    ADC_MUXPOS_AIN1_gc,
    ADC_MUXPOS_AIN2_gc,
    ADC_MUXPOS_AIN3_gc,
    ADC_MUXPOS_AIN4_gc,
    ADC_MUXPOS_AIN5_gc
};
static uint16_t flex_results[FLEX_COUNT];


// Init Params: VDD as reference, 12-bit resolution, Prescaler 16
void FlexAdcInit(void){

    VREF.ADC0REF  = VREF_REFSEL_VDD_gc;
    ADC0.CTRLC    = ADC_PRESC_DIV16_gc; // 24 MHz / 16 = 1.5 MHz (max CLK_ADC is 2 MHz)
    ADC0.SAMPCTRL = 10;
    ADC0.CTRLA    = ADC_RESSEL_12BIT_gc | ADC_ENABLE_bm;
}


// Set up the input pins and ADC.
void FlexInit(void){

    // Set the direction of pins to input
    FLEX_PORT.DIRCLR = THUMB_FLEX | INDEX_FLEX | MIDDLE_FLEX | RING_FLEX | PINKY_FLEX;

    // Disable digital input buffer for flex sensor
    FLEX_PORT.PIN1CTRL = PORT_ISC_INPUT_DISABLE_gc;
    FLEX_PORT.PIN2CTRL = PORT_ISC_INPUT_DISABLE_gc;
    FLEX_PORT.PIN3CTRL = PORT_ISC_INPUT_DISABLE_gc;
    FLEX_PORT.PIN4CTRL = PORT_ISC_INPUT_DISABLE_gc;
    FLEX_PORT.PIN5CTRL = PORT_ISC_INPUT_DISABLE_gc;
    // Initialize the ADC
    FlexAdcInit();
}


// Read 1 Value [0, 4095].
uint16_t FlexRead(uint8_t sensor){

    ADC0.MUXPOS  = sensor;

    // Throw away 1st conv
    uint16_t result = 0;
    for (uint8_t i = 0; i < 2; i++) {
        ADC0.COMMAND = ADC_STCONV_bm;
        // Wait for conversion to complete
        while ( !(ADC0.INTFLAGS & ADC_RESRDY_bm) );  // wait
        result = ADC0.RES;
    }
    return result;
}

// Last raw ADC value [0, 4095] from FlexUpdateAll
uint16_t FlexGetRaw(uint8_t sensor){

    if (sensor >= FLEX_COUNT)
        return 0;

    return flex_results[sensor];
}

// Read every sensor and store the results
void FlexUpdateAll(void){

    for (uint8_t i = 0; i < FLEX_COUNT; i++)
        flex_results[i] = FlexRead(fingers[i]);
}

// Flex bend as per-mille of range (0 = straight, 1000 = fully bent)
uint16_t FlexGetBend(uint8_t sensor){

    if (sensor >= FLEX_COUNT)
        return 0;

    uint16_t value = flex_results[sensor];

    if (value >= FLEX_STRAIGHT_RAW)
        return 0;

    if (value <= FLEX_BENT_RAW)
        return 1000;

    // Map the ADC value to bend (0-1000)
    uint16_t bend = (uint32_t)(FLEX_STRAIGHT_RAW - value) * 1000 / (FLEX_STRAIGHT_RAW - FLEX_BENT_RAW);

    return bend;
}
