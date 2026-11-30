#include <avr/io.h>
#include <stdint.h>
#include "extadc.h"

#define EXTADC_CS_PORT PORTB
#define EXTADC_CS_bm   PIN3_bm   // PB3

static void cs_low(void)  { EXTADC_CS_PORT.OUTCLR = EXTADC_CS_bm; }
static void cs_high(void) { EXTADC_CS_PORT.OUTSET = EXTADC_CS_bm; }

// Send one byte and return the byte received at the same time.
static uint8_t spi_transfer(uint8_t data)
{
    SPI0.DATA = data;
    while (!(SPI0.INTFLAGS & SPI_IF_bm)) {}
    return SPI0.DATA;
}

void ExtADC_init(void)
{
    // CS idles high so the ADC ignores LCD traffic on the shared bus.
    cs_high();
    EXTADC_CS_PORT.DIRSET = EXTADC_CS_bm;

    // PA5 (MISO) is taken over as an input by SPI0 in master mode.
    // SPI0 itself (mode 0, F_CPU/4 = 1 MHz) is configured by lcd_init(),
    // which is within the ADC's clock limit at 3.3 V.
}

uint16_t ExtADC_read(uint8_t channel)
{
    uint8_t hi, lo;
    uint16_t value;

    channel &= 0x07;

    cs_low();

#if EXTADC_IS_12BIT
    // MCP3208: start bit, single-ended, D2 | D1 D0, then 12 result bits.
    spi_transfer(0x06 | (channel >> 2));
    hi = spi_transfer((channel & 0x03) << 6);
    lo = spi_transfer(0x00);
    value = ((uint16_t)(hi & 0x0F) << 8) | lo;
#else
    // MCP3008: start bit, single-ended + channel, then 10 result bits.
    spi_transfer(0x01);
    hi = spi_transfer(0x80 | (channel << 4));
    lo = spi_transfer(0x00);
    value = ((uint16_t)(hi & 0x03) << 8) | lo;
    value <<= 2;   // scale 0-1023 to 0-4092
#endif

    cs_high();

    return value;
}
