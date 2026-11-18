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


// Initialize the ADC for flex sensor readings (VDD as reference, 12-bit resolution, prescaler 4)
void FlexAdcInit(void){

    VREF.ADC0REF = VREF_REFSEL_VDD_gc;
    ADC0.CTRLC   = ADC_PRESC_DIV4_gc;
    ADC0.CTRLA   = ADC_RESSEL_12BIT_gc | ADC_ENABLE_bm;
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
    ADC0.COMMAND = ADC_STCONV_bm;

    // Wait for conversion to complete (reading RES clears RESRDY)
    while ( !(ADC0.INTFLAGS & ADC_RESRDY_bm) );  // wait
    return ADC0.RES;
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

    if (value < FLEX_STRAIGHT_THRESHOLD)
        return 0;

    // Map the ADC value to bend (0-1000); 32-bit math since int is 16-bit on AVR
    uint16_t bend = (uint32_t)(value - FLEX_STRAIGHT_THRESHOLD) * 1000 / (FLEX_ADC_MAX - FLEX_STRAIGHT_THRESHOLD);
    if (bend > 1000)
        bend = 1000;

    return bend;
}
