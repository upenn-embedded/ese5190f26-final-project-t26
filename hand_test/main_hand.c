#define F_CPU 4000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>

#include "ST7735.h"
#include "LCD_GFX.h"
#include "fingertip.h"
#include "extadc.h"
#include "hand.h"

#define SAMPLE_TIME 10
#define CATCH_MS    600
#define RELEASE_MS  50

// Contact thresholds (press / release). Middle, ring and pinky are
#define POINTER_ON  520
#define POINTER_OFF 500
#define MIDDLE_ON   500
#define MIDDLE_OFF  450
#define RING_ON     500
#define RING_OFF    450
#define PINKY_ON    500
#define PINKY_OFF   450
#define THUMB_ON    320
#define THUMB_OFF   300
#define PALM_ON     500
#define PALM_OFF    450

// Hand position: right side of the screen, vertically centred.
#define HAND_X 80
#define HAND_Y ((LCD_HEIGHT - HAND_HEIGHT) / 2)

// Sensor order matches the HAND_ flag bits: bit i = sensor i.
#define NUM_SENSORS 6
#define FINGER_MASK (HAND_INDEX | HAND_MIDDLE | HAND_RING | HAND_PINKY | HAND_THUMB)

static const uint16_t onThreshold[NUM_SENSORS] = {
    POINTER_ON, MIDDLE_ON, RING_ON, PINKY_ON, THUMB_ON, PALM_ON
};
static const uint16_t offThreshold[NUM_SENSORS] = {
    POINTER_OFF, MIDDLE_OFF, RING_OFF, PINKY_OFF, THUMB_OFF, PALM_OFF
};

static uint16_t readADC(uint8_t channel)
{
    ADC0.MUXPOS = channel;
    uint16_t value = 0;
    for (uint8_t i = 0; i < 2; i++)
    {
        ADC0.INTFLAGS = ADC_RESRDY_bm;
        ADC0.COMMAND = ADC_STCONV_bm;
        while (!(ADC0.INTFLAGS & ADC_RESRDY_bm)) {}
        value = ADC0.RES;
    }
    return value;
}

static uint16_t readSensor(uint8_t i)
{
    switch (i)
    {
        case 0:  return readADC(ADC_MUXPOS_AIN1_gc);        // index  (PD1)
        case 1:  return ExtADC_read(EXTADC_MIDDLE_CH);      // middle (CH4)
        case 2:  return ExtADC_read(EXTADC_RING_CH);        // ring   (CH5)
        case 3:  return ExtADC_read(EXTADC_PINKY_CH);       // pinky  (CH6)
        case 4:  return readADC(ADC_MUXPOS_AIN2_gc);        // thumb  (PD2)
        default: return readADC(ADC_MUXPOS_AIN0_gc);        // palm   (PD0)
    }
}

static uint8_t countBits(uint8_t v)
{
    uint8_t n = 0;
    while (v) { n += v & 1; v >>= 1; }
    return n;
}

volatile unsigned long milliseconds = 0;

ISR(TCB0_INT_vect)
{
    milliseconds++;
    TCB0.INTFLAGS = TCB_CAPT_bm;
}

static void Timer_init(void)
{
    TCB0.CTRLA = 0;
    TCB0.CTRLB = TCB_CNTMODE_INT_gc;
    TCB0.CCMP = 1999;
    TCB0.INTFLAGS = TCB_CAPT_bm;
    TCB0.INTCTRL = TCB_CAPT_bm;
    TCB0.CTRLA = 0x03;
    sei();
}

static unsigned long Timer_getMilliseconds(void)
{
    unsigned long time;
    unsigned char savedSREG = SREG;
    cli();
    time = milliseconds;
    SREG = savedSREG;
    return time;
}

int main(void)
{
    char buffer[32];

    // Internal ADC (PD1-PD5) and palm pin (PD0)
    Fingertip_init();
    PORTD.DIRCLR = PIN0_bm;
    PORTD.PIN0CTRL = PORT_ISC_INPUT_DISABLE_gc;
    ADC0.SAMPCTRL = 10;

    // Keep the external ADC deselected before any SPI traffic.
    PORTB.OUTSET = PIN3_bm;
    PORTB.DIRSET = PIN3_bm;

    lcd_init();
    ExtADC_init();
    Timer_init();

    // Session page, same text and positions as main.c
    LCD_setScreen(BLACK);
    LCD_drawString(5, 5, "RELEASE ALL    ", GREEN, BLACK);
    LCD_drawString(5, 20, "ATTEMPTS: 0", WHITE, BLACK);
    LCD_drawString(5, 35, "X:  +0 Y:  +0", WHITE, BLACK);
    LCD_drawString(5, 50, "Z:  +0 DEG", WHITE, BLACK);
    LCD_drawString(5, 75, "PALM: --", WHITE, BLACK);
    LCD_drawString(5, 110, "HOLD BOTH TO END", YELLOW, BLACK);

    // Plain hand until the first attempt finishes.
    Hand_draw(HAND_X, HAND_Y, HAND_NONE);

    uint8_t contactMask = 0;      // sensors currently in contact
    uint8_t catchMask = 0;        // sensors held >= CATCH_MS right now
    uint8_t usedMask = 0;         // sensors that reached catch level this attempt
    unsigned long pressStart[NUM_SENSORS] = {0};

    uint8_t armed = 0, active = 0, releasing = 0, grip = 0;
    unsigned long releaseStart = 0;
    uint16_t caught = 0, dropped = 0;

    unsigned long previousSampleTime = Timer_getMilliseconds();

    while (1)
    {
        unsigned long now = Timer_getMilliseconds();
        if (now - previousSampleTime < SAMPLE_TIME)
            continue;
        previousSampleTime = now;

        // Read sensors, track contact and hold time
        for (uint8_t i = 0; i < NUM_SENSORS; i++)
        {
            uint8_t bit = 1 << i;
            uint8_t was = contactMask & bit;
            uint16_t value = readSensor(i);

            uint8_t on = was ? (value > offThreshold[i])
                             : (value >= onThreshold[i]);

            if (on && !was)
                pressStart[i] = now;

            if (on)
                contactMask |= bit;
            else
                contactMask &= ~bit;

            if (on && now - pressStart[i] >= CATCH_MS)
                catchMask |= bit;
            else
                catchMask &= ~bit;
        }

        // Wait for everything to be released once at the start
        if (!armed)
        {
            if (!contactMask)
            {
                armed = 1;
                LCD_drawString(5, 5, "READY!         ", GREEN, BLACK);
            }
            continue;
        }

        // Attempt starts on any contact
        if (!active && contactMask)
        {
            active = 1;
            usedMask = 0;
            grip = 0;
            releasing = 0;
        }

        if (!active)
            continue;

        // Same rule as the LEDs: remember each sensor that reached catch level.
        usedMask |= catchMask;

        // Simplified catch rule: two or more fingers at catch level together.
        if (countBits(catchMask & FINGER_MASK) >= 2)
            grip = 1;

        // Attempt ends once everything is released for RELEASE_MS
        if (contactMask)
        {
            releasing = 0;
            continue;
        }

        if (!releasing)
        {
            releasing = 1;
            releaseStart = now;
        }

        if (now - releaseStart < RELEASE_MS)
            continue;

        active = 0;
        releasing = 0;

        if (grip)
        {
            caught++;
            LCD_drawString(5, 5, "CATCH DETECTED!", GREEN, BLACK);
        }
        else
        {
            dropped++;
            LCD_drawString(5, 5, "DROP DETECTED! ", RED, BLACK);
        }

        snprintf(buffer, sizeof(buffer), "ATTEMPTS: %5u",
                 (unsigned)(caught + dropped));
        LCD_drawString(5, 20, buffer, WHITE, BLACK);

        if (usedMask & HAND_PALM)
            LCD_drawString(5, 75, "PALM: CONTACT   ", GREEN, BLACK);
        else
            LCD_drawString(5, 75, "PALM: NO CONTACT", YELLOW, BLACK);

        // Hand with this attempt's catch-level contacts in green.
        Hand_draw(HAND_X, HAND_Y, usedMask);
    }
}
