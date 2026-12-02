#ifndef EXTADC_H
#define EXTADC_H
#include <stdint.h>
// PA4 MOSI, PA5 MISO, PA6 SCK, PB3 CS
#define EXTADC_THUMB_FLEX_CH 0
#define EXTADC_MIDDLE_FLEX_CH 1
#define EXTADC_RING_FLEX_CH 2
#define EXTADC_PINKY_FLEX_CH 3
#define EXTADC_MIDDLE_CH 4
#define EXTADC_RING_CH 5
#define EXTADC_PINKY_CH 6
void ExtADC_init(void);
uint16_t ExtADC_read(uint8_t channel);
#endif
