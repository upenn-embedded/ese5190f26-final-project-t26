#ifndef FLEX_H
#define FLEX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


#define FLEX_PORT PORTD
#define INDEX_FLEX PIN7_bm

#define FLEX_COUNT 5
#define FLEX_ADC_MAX 4095

#define FLEX_STRAIGHT_RAW 0
#define FLEX_BENT_RAW 3863


void FlexAdcInit(void);

void FlexInit(void);

uint16_t FlexRead(uint8_t sensor);

void FlexUpdateAll(void);

// Flex bend scaled from 0 (straight) to 1000 (fully bent)
uint16_t FlexGetBend(uint8_t sensor);

uint16_t FlexGetRaw(uint8_t sensor);

#ifdef __cplusplus
}
#endif

#endif  // FLEX_H
