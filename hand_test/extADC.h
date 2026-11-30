#ifndef EXTADC_H
#define EXTADC_H

#include <stdint.h>

// External 8-channel SPI ADC (MCP3008 / MCP3208 pinout).
// Shares SPI0 with the LCD:
//   PA4 = MOSI -> DIN
//   PA5 = MISO <- DOUT
//   PA6 = SCK  -> CLK
//   PB3 = CS   -> CS/SHDN
//
// Set to 1 for an MCP3208 (12-bit), 0 for an MCP3008 (10-bit).
#define EXTADC_IS_12BIT 0

// Channel used by each finger FSR. Change to match your wiring.
#define EXTADC_MIDDLE_CH 4
#define EXTADC_RING_CH   5
#define EXTADC_PINKY_CH  6

// Call AFTER lcd_init() (lcd_init() sets up SPI0).
void ExtADC_init(void);

// Read one channel (0-7). Always returns a 0-4095 value so thresholds are on
// the same scale as the AVR's own 12-bit ADC (MCP3008 results are scaled x4).
uint16_t ExtADC_read(uint8_t channel);

#endif
