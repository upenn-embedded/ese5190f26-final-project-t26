#ifndef FLEX_H
#define FLEX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


#define FLEX_PORT PORTD
#define THUMB_FLEX PIN1_bm
#define INDEX_FLEX PIN2_bm
#define MIDDLE_FLEX PIN3_bm
#define RING_FLEX PIN4_bm
#define PINKY_FLEX PIN5_bm

#define FLEX_COUNT 5
#define FLEX_ADC_MAX 4095

// Calibrate Flex Sensors
#define FLEX_STRAIGHT_RAW 2550
#define FLEX_BENT_RAW 1150


// Init Params: VDD as reference, 12-bit resolution, Prescaler 16
void FlexAdcInit(void);

// Set up the input pins and ADC.
void FlexInit(void);

// Read 1 Value [0, 4095].
uint16_t FlexRead(uint8_t sensor);

// Read every sensor and store the results
void FlexUpdateAll(void);

// Flex bend scaled from 0 (straight) to 1000 (fully bent)
uint16_t FlexGetBend(uint8_t sensor);

// Last raw ADC value [0, 4095] read from FlexUpdateAll
uint16_t FlexGetRaw(uint8_t sensor);

#ifdef __cplusplus
}
#endif

#endif  // FLEX_H
