#ifndef FLEX_H
#define FLEX_H

#include <stdint.h>


#define FLEX_PORT PORTD
#define THUMB_FLEX PIN1_bm
#define INDEX_FLEX PIN2_bm
#define MIDDLE_FLEX PIN3_bm
#define RING_FLEX PIN4_bm
#define PINKY_FLEX PIN5_bm

#define FLEX_COUNT 5
#define FLEX_ADC_MAX 4095
#define FLEX_STRAIGHT_THRESHOLD 50


// Initialize the ADC for flex sensor readings (VDD as reference, 12-bit resolution, prescaler 4)
void FlexAdcInit(void);

// Set up the input pins and ADC.
void FlexInit(void);

// Read 1 Value [0, 4095].
uint16_t FlexRead(uint8_t sensor);

// Read every sensor and store the results
void FlexUpdateAll(void);

// Flex bend scaled from 0 (straight) to 1000 (fully bent)
uint16_t FlexGetBend(uint8_t sensor);

#endif  // FLEX_H
