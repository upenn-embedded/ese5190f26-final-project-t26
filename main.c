
#define F_CPU 4000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#include "fingertip.h"
#include "ST7735.h"
#include "LCD_GFX.h"

// Pointer finger FSR connected to PD1
#define POINTER_FINGER 0

// Hold for 3 seconds
#define HOLD_TIME 3000
#define SAMPLE_TIME 10

int main(void)
{
    uint16_t holdTime = 0;
    uint8_t sessionStarted = 0;
    uint8_t lastCount = 3;

    Fingertip_init();
    lcd_init();

    LCD_setScreen(BLACK);

    LCD_drawString(10, 20,
                   "SMART GLOVE",
                   CYAN, BLACK);

    LCD_drawString(10, 70,
                   "HOLD FOR 3 SEC",
                   YELLOW, BLACK);

    LCD_drawString(75, 95,
                   "3",
                   WHITE, BLACK);

    while (sessionStarted == 0)
    {
        Fingertip_update();

        if (Fingertip_isContact(POINTER_FINGER))
        {
            holdTime += SAMPLE_TIME;

            // Once 3 seconds reached,
            // permanently start session
            if (holdTime >= HOLD_TIME)
            {
                sessionStarted = 1;
                break;
            }
        }
        else
        {
            holdTime = 0;
        }

        // Update 3-second countdown
        uint8_t count = 3 - (holdTime / 1000);

        if (count != lastCount)
        {
            if (count == 3)
                LCD_drawString(75, 95, "3", WHITE, BLACK);
            else if (count == 2)
                LCD_drawString(75, 95, "2", WHITE, BLACK);
            else if (count == 1)
                LCD_drawString(75, 95, "1", WHITE, BLACK);

            lastCount = count;
        }

        _delay_ms(SAMPLE_TIME);
    }

    LCD_setScreen(BLACK);

    LCD_drawString(20, 55,
                   "SESSION STARTED",
                   GREEN, BLACK);

    _delay_ms(1500);

    LCD_setScreen(BLACK);

    LCD_drawString(10, 25,
                   "GET IN CATCH",
                   CYAN, BLACK);

    LCD_drawString(10, 40,
                   "READY POSITION",
                   CYAN, BLACK);

    LCD_drawString(10, 65,
                   "YOU HAVE 5 SEC",
                   YELLOW, BLACK);


    for (int8_t i = 5; i >= 1; i--)
    {
        char number[2];

        number[0] = '0' + i;
        number[1] = '\0';

        LCD_drawString(75, 95,
                       number,
                       WHITE, BLACK);

        _delay_ms(1000);
    }

    LCD_setScreen(BLACK);

    LCD_drawString(65, 55,
                   "READY!",
                   GREEN, BLACK);

    // Stay here until IMU is added
    while (1)
    {
    }
}
