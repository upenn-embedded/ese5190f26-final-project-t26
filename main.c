
#define F_CPU 4000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#include "fingertip.h"
#include "ST7735.h"
#include "LCD_GFX.h"

// Pointer finger FSR connected to PD1
#define POINTER_FINGER 0

// Hold time: 3 seconds
#define HOLD_TIME 3000

// Check pressure every 10 ms
#define SAMPLE_TIME 10

int main(void)
{
    uint16_t holdTime = 0;

    Fingertip_init();

    lcd_init();

    LCD_setScreen(BLACK);

    LCD_drawString(10, 20,
                   "SMART GLOVE",
                   CYAN, BLACK);

    LCD_drawString(10, 70,
                   "HOLD FOR 3 SEC",
                   YELLOW, BLACK);

    while (1)
    {
        Fingertip_update();

        if (Fingertip_isContact(POINTER_FINGER))
        {
            holdTime += SAMPLE_TIME;

            if (holdTime >= HOLD_TIME)
            {
                LCD_setScreen(BLACK);

                LCD_drawString(20, 50,
                               "SESSION STARTED",
                               GREEN, BLACK);

                while (1)
                {
                }
            }
        }
        else
        {
            // Reset timer if pressure is released
            holdTime = 0;
        }

        _delay_ms(SAMPLE_TIME);
    }
}
