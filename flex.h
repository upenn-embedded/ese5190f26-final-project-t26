

#ifndef FLEX_H
#define FLEX_H

#include <stdint.h>

// 5 Sensors -> 5 Fingers
#define FLEX_COUNT 5

// 12-bit ADC full scale.
#define FLEX_ADC_MAX 4095

// ADC Reading Floor. Tune based on testing.
#define FLEX_TOUCH_THRESHOLD 50

// Set up the input pins and ADC.
void FlexInit(void);

// 1 Reading returning raw value (0 to 4095).
uint16_t FlexRead(uint8_t sensor);

// Read every sensor and store the results
void FlexUpdate(void);

// Raw ADC value from the last FlexUpdate().
uint16_t FlexGetValue(uint8_t sensor);

// 1 if the strip is being pressed, 0 if not (from the last FlexUpdate()).
uint8_t FlexIsTouched(uint8_t sensor);

// Press position in tenths of a mm (0-1000)
// Returns 0 if the strip is not touched.
uint16_t FlexGetPosition(uint8_t sensor);

#endif