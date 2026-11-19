
#define F_CPU 4000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#include "fingertip.h"
#include "ST7735.h"
#include "LCD_GFX.h"

// Pointer finger FSR connected to PD1
// Finger index 0 in fingertip.c
#define POINTER_FINGER 0

// Hold time: 3 seconds
#define HOLD_TIME 3000

// Check pressure every 10 ms
#define SAMPLE_TIME 10

int main(void)
{
    uint16_t holdTime = 0;

    // Initialize fingertip FSRs
    Fingertip_init();

    // Initialize LCD
    lcd_init();

    // Clear LCD screen
    LCD_setScreen(BLACK);

    // Display starting instructions
    LCD_drawString(10, 20,
                   "SMART GLOVE",
                   CYAN, BLACK);

    LCD_drawString(10, 50,
                   "PRESS POINTER FSR",
                   WHITE, BLACK);

    LCD_drawString(10, 70,
                   "HOLD FOR 3 SEC",
                   YELLOW, BLACK);

    while (1)
    {
        // Update fingertip sensor readings
        Fingertip_update();

        // Check if pointer finger is pressed
        if (Fingertip_isContact(POINTER_FINGER))
        {
            // Increase hold time
            holdTime += SAMPLE_TIME;

            // Check if 3 seconds have passed
            if (holdTime >= HOLD_TIME)
            {
                // Clear screen
                LCD_setScreen(BLACK);

                // Display session started message
                LCD_drawString(20, 50,
                               "SESSION STARTED",
                               GREEN, BLACK);

                // Stay on this screen for now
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

        // Wait 10 ms before checking again
        _delay_ms(SAMPLE_TIME);
    }
}
