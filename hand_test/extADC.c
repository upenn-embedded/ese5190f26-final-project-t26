#include <avr/io.h>
#include <stdint.h>
#include "extadc.h"

#define EXTADC_CS_PORT PORTB
#define EXTADC_CS_bm   PIN3_bm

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
}

uint16_t ExtADC_read(uint8_t channel)
{
    uint8_t hi, lo;
    uint16_t value;

    channel &= 0x07;

    cs_low();

    // MCP3008: start bit, single-ended + channel, then 10 result bits.
    spi_transfer(0x01);
    hi = spi_transfer(0x80 | (channel << 4));
    lo = spi_transfer(0x00);

    cs_high();

    value = ((uint16_t)(hi & 0x03) << 8) | lo;

    return value <<= 2;
}
