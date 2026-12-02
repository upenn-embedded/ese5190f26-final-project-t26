#ifndef EXTADC_H
#define EXTADC_H

#include <stdint.h>

// PA4 = MOSI -> DIN
// PA5 = MISO <- DOUT
// PA6 = SCK  -> CLK
// PB3 = CS   -> CS/SHDN
#define EXTADC_MIDDLE_CH 4
#define EXTADC_RING_CH   5
#define EXTADC_PINKY_CH  6

// Call AFTER lcd_init() (lcd_init() sets up SPI0).
void ExtADC_init(void);

// Result is scaled to 0-4092 so thresholds are on the same scale as the AVR's 12-bit ADC.
uint16_t ExtADC_read(uint8_t channel);

#endif