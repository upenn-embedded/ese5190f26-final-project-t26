#define F_CPU 4000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fingertip.h"
#include "palm.h"
#include "flex.h"
#include "imu.h"
#include "ST7735.h"
#include "lcd_gfx.h"

// FSR SETTINGS

#define POINTER_FINGER 0
#define THUMB_FINGER 1
#define HOLD_TIME 3000
#define SAMPLE_TIME 10
#define COUNTDOWN_X 77

// Preliminary session thresholds (adjust after sensor testing)
#define FLEX_BEND 2000
#define CATCH_MS 600
#define MOTION_DEG 3
#define RELEASE_MS 50

// CONTACT LEDs (active high: pin -> resistor -> LED -> GND)
// PORTE is used because it isn't shared with anything else here and,
// unlike PORTC, it runs from the normal VDD (not VDDIO2).
#define LED_PORT      PORTE
#define LED_INDEX_bm  PIN0_bm   // PE0 = index finger LED
#define LED_THUMB_bm  PIN1_bm   // PE1 = thumb LED
#define LED_HOLD_MS   3000      // keep LEDs on after a result is shown

// WAIT FUNCTION

void wait_ms(uint16_t duration)
{
    while (duration >= 10)
    {
        _delay_ms(10);
        duration -= 10;
    }
}

// TIMER

volatile unsigned long milliseconds = 0;

ISR(TCB0_INT_vect)
{
    milliseconds++;
    TCB0.INTFLAGS = TCB_CAPT_bm;
}

void Timer_init(void)
{
    TCB0.CTRLA = 0;
    TCB0.CTRLB = TCB_CNTMODE_INT_gc;
    TCB0.CCMP = 1999;
    TCB0.INTFLAGS = TCB_CAPT_bm;
    TCB0.INTCTRL = TCB_CAPT_bm;
    TCB0.CTRLA = 0x03;

    sei();
}

unsigned long Timer_getMilliseconds(void)
{
    unsigned long time;

    unsigned char savedSREG = SREG;
    cli();

    time = milliseconds;

    SREG = savedSREG;

    return time;
}

// LCD

void displayCountdown(uint8_t number, uint8_t y)
{
    char text[2];

    text[0] = '0' + number;
    text[1] = '\0';

    LCD_drawString(COUNTDOWN_X, y, text, WHITE, BLACK);
}

// LEDS

static void LED_init(void)
{
    LED_PORT.OUTCLR = LED_INDEX_bm | LED_THUMB_bm;
    LED_PORT.DIRSET = LED_INDEX_bm | LED_THUMB_bm;
}

static void LED_write(uint8_t pin_bm, uint8_t on)
{
    if (on)
        LED_PORT.OUTSET = pin_bm;
    else
        LED_PORT.OUTCLR = pin_bm;
}

// Store LCD text, position, color, and drawing progress.
#define LCD_GROUP_COUNT 6
#define LCD_CHARS_PER_LOOP 5
static struct {
    char text[32];
    uint8_t pos, len, y;
    uint16_t color;
} lcdGroup[LCD_GROUP_COUNT];

// Prepare a line of text for drawing on the LCD.
static void queueLine(uint8_t line, uint8_t y, const char *text, uint16_t color)
{
    strncpy(lcdGroup[line].text, text, sizeof(lcdGroup[line].text)-1);
    lcdGroup[line].text[sizeof(lcdGroup[line].text)-1] = 0;
    lcdGroup[line].len = (uint8_t)strlen(lcdGroup[line].text);
    lcdGroup[line].pos = 0;
    lcdGroup[line].y = y;
    lcdGroup[line].color = color;
}
// Check whether the line has characters left to draw.
static uint8_t lcdPending(uint8_t line)
{
    return lcdGroup[line].pos < lcdGroup[line].len;
}
// Draw up to five characters per loop to avoid blocking sensor updates.
static void charLCD(void)
{
    for (uint8_t j = 0; j < LCD_GROUP_COUNT; j++) {
        if (!lcdPending(j)) continue;
        for (uint8_t n = 0; n < LCD_CHARS_PER_LOOP && lcdPending(j); n++) {
            uint8_t i = lcdGroup[j].pos++;
            LCD_drawChar(5 + 5*i, lcdGroup[j].y,
                         lcdGroup[j].text[i], lcdGroup[j].color, BLACK);
        }
        break;
    }
}

int main(void)
{
    uint8_t firstSession = 1;
    Fingertip_init();
    lcd_init();
    LED_init();

    // VALIDATION GPIO outputs
    PORTB.OUTCLR = PIN3_bm | PIN4_bm | PIN5_bm;
    PORTB.DIRSET = PIN3_bm | PIN4_bm | PIN5_bm;

    while (1)
    {
    // FSR variables
    uint16_t holdTime = 0;
    uint8_t lastCountdown = 0;

    // IMU variables
    int xAngle = 0;
    int yAngle = 0;
    int gzRaw = 0;

    float gyroBiasRaw = 0.0f;
    float zRate = 0.0f;
    float yaw = 0.0f;
    float unusedRate;

    int fifoResult;

    // Calibration sums
    int32_t xSum = 0;
    int32_t ySum = 0;

    uint32_t orientationSamples = 0;

    // Global orientation at the end of calibration
    int xGlobal = 0;
    int yGlobal = 0;
    int zGlobal = 0;

    // Zero reference
    int xReference = 0;
    int yReference = 0;
    int zReference = 0;

    // Timing
    unsigned long currentTime;
    unsigned long calibrationStart;
    unsigned long previousSampleTime;
    unsigned long elapsedTime;

    uint8_t lastCalibrationCountdown = 0;

    char buffer[32];

    // INITIALIZE FSRs AND LCD ONLY
    if (firstSession)
    {
    LCD_setScreen(BLACK);

    // ORIGINAL FSR START SCREEN
    LCD_drawString(10, 20,
                   "SMART GLOVE",
                   CYAN, BLACK);

    LCD_drawString(10, 50,
                   "PRESS POINTER FSR",
                   WHITE, BLACK);

    LCD_drawString(10, 70,
                   "HOLD FOR 3 SEC",
                   YELLOW, BLACK);

    }
    uint8_t countdownY = firstSession ? 90 : 115;
    firstSession = 0;
    // WAIT FOR POINTER FSR
    while (1)
    {
        Fingertip_update();

        if (Fingertip_isContact(POINTER_FINGER))
        {
            holdTime += SAMPLE_TIME;

            uint8_t remaining = 3 - (holdTime / 1000);

            if (remaining > 0 && remaining != lastCountdown)
            {
                displayCountdown(remaining, countdownY);
                lastCountdown = remaining;
            }

            if (holdTime >= HOLD_TIME)
            {
                break;
            }
        }
        else
        {
            holdTime = 0;

            if (lastCountdown != 0)
            {
                LCD_drawString(COUNTDOWN_X, countdownY, " ", WHITE, BLACK);
                lastCountdown = 0;
            }
        }

        _delay_ms(SAMPLE_TIME);
    }

    // SESSION STARTED
    LED_write(LED_INDEX_bm | LED_THUMB_bm, 0);
    LCD_setScreen(BLACK);

    LCD_drawString(20, 50, "SESSION STARTED", GREEN, BLACK);

    wait_ms(1000);

    // INITIALIZE IMU
    I2C_init();

    _delay_ms(200);

    if (!IMU_init())
    {
        LCD_setScreen(BLACK);
        LCD_drawString(10, 40, "IMU NOT FOUND", RED, BLACK);

        while (1)
        {
        }
    }

    // CALIBRATE GYROSCOPE BIAS
    LCD_setScreen(BLACK);

    LCD_drawString(15, 30, "KEEP STILL", CYAN, BLACK);
    LCD_drawString(10, 55, "GYRO CALIBRATION", WHITE, BLACK);

    // Collect 104 stationary gyroscope samples.
    if (!IMU_calibrateGyroZ(&gyroBiasRaw))
    {
        LCD_setScreen(BLACK);
        LCD_drawString(10, 40, "GYRO CAL ERROR", RED, BLACK);

        while (1)
        {
        }
    }

    // CATCHING POSITION INSTRUCTIONS
    LCD_setScreen(BLACK);

    LCD_drawString(12, 20, "GET IN CATCHING", BLUE, BLACK);
    LCD_drawString(35, 40, "POSITION NOW", BLUE, BLACK);
    LCD_drawString(15, 65, "HOLD POSITION", YELLOW, BLACK);

    // Initialize timer for 5-second calibration.
    Timer_init();

    // Discard any old FIFO samples before starting.
    do
    {
        fifoResult = IMU_readGyroFIFO(&gzRaw);

    } while (fifoResult > 0);

    if (fifoResult < 0)
    {
        LCD_setScreen(BLACK);
        LCD_drawString(10, 40, "FIFO READ ERROR", RED, BLACK);

        while (1)
        {
        }
    }

    // Start Z rotation at zero.
    yaw = 0.0f;

    calibrationStart = Timer_getMilliseconds();
    previousSampleTime = calibrationStart;

    lastCalibrationCountdown = 0;

    // FIVE-SECOND CALIBRATION
    while (1)
    {
        currentTime = Timer_getMilliseconds();

        elapsedTime = currentTime - calibrationStart;

        if (elapsedTime >= 5000)
        {
            break;
        }

        // Display countdown: 5, 4, 3, 2, 1.
        uint8_t remaining = 5 - (elapsedTime / 1000);

        if (remaining != lastCalibrationCountdown)
        {
            displayCountdown(remaining, 95);
            lastCalibrationCountdown = remaining;
        }

        // Drain every available gyroscope FIFO sample.
        do
        {
            fifoResult = IMU_readGyroFIFO(&gzRaw);

            if (fifoResult == 1)
            {
                // Subtract stationary gyroscope bias.
                zRate =
                    ((float)gzRaw - gyroBiasRaw) * 0.00875f;

                // Integrate one sensor sample.
                yaw += zRate / 104.0f;
            }

        } while (fifoResult > 0);

        if (fifoResult < 0)
        {
            LCD_setScreen(BLACK);
            LCD_drawString(10, 40, "FIFO READ ERROR", RED, BLACK);

            while (1)
            {
            }
        }

        // Collect X and Y orientation samples every 10 ms.
        currentTime = Timer_getMilliseconds();

        if ((unsigned long)(currentTime - previousSampleTime) >= 10)
        {
            previousSampleTime = currentTime;

            if (IMU_getAngles(&xAngle, &yAngle, &unusedRate))
            {
                xSum += xAngle;
                ySum += yAngle;

                orientationSamples++;
            }
        }
    }

    // CALCULATE GLOBAL XYZ VALUES
    if (orientationSamples == 0)
    {
        LCD_setScreen(BLACK);
        LCD_drawString(10, 40, "ACCEL CAL ERROR", RED, BLACK);

        while (1)
        {
        }
    }

    // Average global X and Y during the 5 seconds.
    xGlobal = (int)(xSum / (int32_t)orientationSamples);
    yGlobal = (int)(ySum / (int32_t)orientationSamples);

    // Global Z is accumulated relative rotation during calibration.
    zGlobal = (int)yaw;

    // SAVE ZERO REFERENCE
    xReference = xGlobal;
    yReference = yGlobal;
    zReference = zGlobal;

    // DISPLAY CALIBRATION RESULTS
    LCD_setScreen(BLACK);

    LCD_drawString(5, 5, "GLOBAL XYZ", CYAN, BLACK);

    sprintf(buffer, "X: %d deg", xGlobal);
    LCD_drawString(5, 20, buffer, WHITE, BLACK);

    sprintf(buffer, "Y: %d deg", yGlobal);
    queueLine(4, 35, buffer, WHITE);

    sprintf(buffer, "Z: %d deg", zGlobal);
    queueLine(5, 50, buffer, WHITE);

    LCD_drawString(5, 75, "ZERO REFERENCE", GREEN, BLACK);

    sprintf(buffer, "X: %d deg", xGlobal - xReference);
    LCD_drawString(5, 90, buffer, WHITE, BLACK);

    sprintf(buffer, "Y: %d deg", yGlobal - yReference);
    LCD_drawString(5, 105, buffer, WHITE, BLACK);

    sprintf(buffer, "Z: %d deg", zGlobal - zReference);
    LCD_drawString(5, 119, buffer, WHITE, BLACK);

    wait_ms(1000);

    // Configure additional sensors after calibration.
    uint8_t oldSample = ADC0.SAMPCTRL;
    Palm_init();
    FlexInit();
    Fingertip_resetContacts();

    // ACTIVE SESSION
    uint16_t caught = 0, dropped = 0;
    uint8_t armed = 0, active = 0, qualified = 0;
    uint8_t p = 0, t = 0, releasing = 0, stopping = 0;
    uint8_t countdown = 0, line = 0, resultPending = 0;
    memset(lcdGroup, 0, sizeof(lcdGroup));
    uint8_t grip = 0, bentSeen = 0, moved = 0;
    uint8_t palmContact = 0, palmUsed = 0;
    int startX = 0, startY = 0, startZ = 0;
    unsigned long releaseStart = 0, stopStart = 0;
    unsigned long lastDisplay = 0;
    int dx = 0, dy = 0, dz = 0;
    // LED state: which fingers touched during the current attempt,
    // and whether the 3-second post-result hold is running.
    uint8_t indexUsed = 0, thumbUsed = 0, ledHold = 0;
    unsigned long ledHoldStart = 0;
    // Per-finger contact timers: a finger counts toward a catch once it
    // has been in contact continuously for CATCH_MS.
    uint8_t pPrev = 0, tPrev = 0;
    unsigned long pStart = 0, tStart = 0;
    char *status = "READY!         ";
    uint16_t statusColor = GREEN;

    LCD_setScreen(BLACK);
    LCD_drawString(5, 5, "RELEASE ALL    ", statusColor, BLACK);
    LCD_drawString(5, 20, "ATTEMPTS: 0", WHITE, BLACK);
    LCD_drawString(5, 75, "PALM: --", WHITE, BLACK);
    LCD_drawString(5, 110, "HOLD BOTH TO END", YELLOW, BLACK);
    previousSampleTime = Timer_getMilliseconds();

    while (1)
    {
        currentTime = Timer_getMilliseconds();
        if (currentTime - previousSampleTime < SAMPLE_TIME)
            continue;
        previousSampleTime = currentTime;

        // Read the four connected sensors using their drivers.
        Fingertip_updateActive();
        Palm_update();
        PORTB.OUTTGL = PIN3_bm; // Completed FSR sample set
        FlexUpdateAll();

        p = Fingertip_isContact(POINTER_FINGER);
        t = Fingertip_isContact(THUMB_FINGER);
        palmContact = Palm_isContact();
        uint8_t bent = FlexGetRaw(1) <= FLEX_BEND; // Index flex

        // Track how long each finger has been pressed on its own.
        if (p && !pPrev) pStart = currentTime;
        if (t && !tPrev) tStart = currentTime;
        pPrev = p;
        tPrev = t;
        uint8_t pCatch = p && (currentTime - pStart >= CATCH_MS);
        uint8_t tCatch = t && (currentTime - tStart >= CATCH_MS);

        // Release both sensors once after calibration.
        if (!armed && !p && !t && !palmContact)
        {
            armed = 1;
            queueLine(0, 5, status, statusColor);
        }

        // END SESSION: both FSRs held continuously for 3 seconds.
        // Independent of flex and IMU readings.
        if (armed && p && t)
        {
            if (!stopping)
            {
                stopping = 1;
                stopStart = currentTime;
            }
            unsigned long held = currentTime - stopStart;
            if (held >= HOLD_TIME) break;
            uint8_t remaining = 3 - held / 1000;
            if (remaining != countdown)
            {
                countdown = remaining;
                snprintf(buffer, sizeof(buffer), "END IN %u SEC    ",
                         (unsigned)countdown);
                queueLine(3, 110, buffer, YELLOW);
            }
        }
        else
        {
            stopping = 0;
            if (countdown)
            {
                countdown = 0;
                queueLine(3, 110, "HOLD BOTH TO END", YELLOW);
            }
        }

        // CATCH / DROP DETECTION
        if (armed)
        {
            if (!active && (p || t || palmContact))
            {
                active = 1;
                qualified = 0;
                grip = bentSeen = moved = 0;
                startX = dx; startY = dy; startZ = dz;
                releasing = 0;

                // A new attempt cancels the previous result's LED hold.
                indexUsed = thumbUsed = palmUsed = 0;
                ledHold = 0;
                if (resultPending) { resultPending = 0; PORTB.OUTCLR = PIN5_bm; }
            }

            if (active)
            {
                if (pCatch) indexUsed = 1;
                if (tCatch) thumbUsed = 1;
                if (palmContact) palmUsed = 1;

                // Both finger FSRs held for CATCH_MS, with bend and movement.
                if (p && t && currentTime - stopStart >= CATCH_MS) grip = 1;
                if ((p || t) && bent) bentSeen = 1;
                if ((p || t) && grip && bentSeen && moved) qualified = 1;

                // Count once, after all three FSRs are released.
                if (!p && !t && !palmContact)
                {
                    if (!releasing)
                    {
                        releasing = 1;
                        releaseStart = currentTime;
                    }
                    if (currentTime - releaseStart >= RELEASE_MS)
                    {
                        PORTB.OUTSET = PIN5_bm; // Classification begins
                        if (qualified)
                        {
                            caught++;
                            status = "CATCH DETECTED!";
                            statusColor = GREEN;
                        }
                        else
                        {
                            dropped++;
                            status = "DROP DETECTED! ";
                            statusColor = RED;
                        }
                        active = 0;
                        releasing = 0;
                        queueLine(0, 5, status, statusColor);
                        snprintf(buffer, sizeof(buffer), "ATTEMPTS: %5u",
                                 (unsigned)(caught + dropped));
                        queueLine(1, 20, buffer, WHITE);
                        queueLine(2, 75, palmUsed ? "PALM: CONTACT   " : "PALM: NO CONTACT",
                                  palmUsed ? GREEN : YELLOW);

                        // Start the hold once the result is on screen.
                        resultPending = 1;
                    }
                }
                else releasing = 0;
            }
        }

        // CONTACT LEDs
        // Each LED lights only when its own finger has held catch-level
        // contact (pressed for CATCH_MS), independent of the other finger.
        // It stays on for LED_HOLD_MS after the result if that finger
        // reached catch-level contact during the attempt.
        if (ledHold && Timer_getMilliseconds() - ledHoldStart >= LED_HOLD_MS)
            ledHold = 0;
        LED_write(LED_INDEX_bm, pCatch || ((ledHold || resultPending) && indexUsed));
        LED_write(LED_THUMB_bm, tCatch || ((ledHold || resultPending) && thumbUsed));

        // Continue IMU orientation without blocking catch detection
        // when a transaction returns an error.
        for (uint8_t n = 0; n < 16; n++)
        {
            fifoResult = IMU_readGyroFIFO(&gzRaw);
            if (fifoResult == 1)
                yaw += ((float)gzRaw - gyroBiasRaw) * 0.00875f / 104.0f;
            if (fifoResult <= 0) break;
        }
        if (fifoResult >= 0 && IMU_getAngles(&xAngle, &yAngle, &unusedRate))
        {
            dx = xAngle - xReference;
            if (dx > 180) dx -= 360;
            if (dx < -180) dx += 360;
            dy = yAngle - yReference;
            float rz = yaw - zReference;
            while (rz > 180.0f) rz -= 360.0f;
            while (rz < -180.0f) rz += 360.0f;
            dz = (int)rz;
            PORTB.OUTTGL = PIN4_bm; // Successful orientation update
            if (active && (p || t))
            {
                if (dx - startX >= MOTION_DEG || startX - dx >= MOTION_DEG ||
                    dy - startY >= MOTION_DEG || startY - dy >= MOTION_DEG ||
                    dz - startZ >= MOTION_DEG || startZ - dz >= MOTION_DEG)
                    moved = 1;
                if (grip && bentSeen && moved) qualified = 1;
            }
        }

        // Update one LCD line at a time. No clearing on catch/drop.
        if (!resultPending && !lcdPending(4) && !lcdPending(5) &&
            currentTime - lastDisplay >= 50)
        {
            lastDisplay = currentTime;
            switch (line)
            {
                case 0:
                    snprintf(buffer, sizeof(buffer), "X:%+4d Y:%+4d", dx, dy);
                    queueLine(4, 35, buffer, WHITE);
                    break;
                case 1:
                    snprintf(buffer, sizeof(buffer), "Z:%+4d DEG", dz);
                    queueLine(5, 50, buffer, WHITE);
                    break;
            }
            line = (line + 1) % 2;
        }
        charLCD();
        if (resultPending && !lcdPending(0) && !lcdPending(1) && !lcdPending(2)) {
            resultPending = 0;
            ledHold = 1;
            ledHoldStart = Timer_getMilliseconds();
            PORTB.OUTCLR = PIN5_bm;
        }
    }
    PORTB.OUTCLR = PIN5_bm;

    // The unfinished attempt used to end the session is not counted.
    ADC0.SAMPCTRL = oldSample;
    LED_write(LED_INDEX_bm | LED_THUMB_bm, 0);
    LCD_setScreen(BLACK);
    LCD_drawString(5, 5, "SESSION ENDED", CYAN, BLACK);
    snprintf(buffer, sizeof(buffer), "ATTEMPTS: %u", (unsigned)(caught+dropped));
    LCD_drawString(5, 25, buffer, WHITE, BLACK);
    snprintf(buffer, sizeof(buffer), "CAUGHT: %u/%u", caught, (unsigned)(caught+dropped));
    LCD_drawString(5, 45, buffer, GREEN, BLACK);
    snprintf(buffer, sizeof(buffer), "DROPPED: %u/%u", dropped, (unsigned)(caught+dropped));
    LCD_drawString(5, 65, buffer, RED, BLACK);
    LCD_drawString(5, 90, "PRESS POINTER 3 SEC", YELLOW, BLACK);
    LCD_drawString(5, 105, "FOR NEW SESSION", YELLOW, BLACK);
    // Release the stop gesture before accepting a new start.
    do { _delay_ms(10); }
    while (!Fingertip_isReleased(POINTER_FINGER) ||
           !Fingertip_isReleased(THUMB_FINGER));
    }
}
