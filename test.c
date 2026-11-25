#define F_CPU 4000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "fingertip.h"
#include "imu.h"
#include "ST7735.h"
#include "lcd_gfx.h"

// FSR SETTINGS

#define POINTER_FINGER 0
#define HOLD_TIME 3000
#define SAMPLE_TIME 10
#define COUNTDOWN_X 77

// Preliminary session thresholds (adjust after sensor testing)
#define POINTER_CONTACT 550
#define POINTER_RELEASE 500
#define THUMB_CONTACT 350
#define THUMB_RELEASE 300
#define FLEX_BEND 2450
#define RELEASE_MS 100
#define CONTACT_MS 100
#define CATCH_MS 500
#define MOTION_DEG 10
#define DISPLAY_MS 50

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

// Read an additional ADC channel, discarding the first conversion.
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

int main(void)
{
    uint8_t firstSession = 1;
    Fingertip_init();
    lcd_init();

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
    LCD_drawString(5, 35, buffer, WHITE, BLACK);

    sprintf(buffer, "Z: %d deg", zGlobal);
    LCD_drawString(5, 50, buffer, WHITE, BLACK);

    LCD_drawString(5, 75, "ZERO REFERENCE", GREEN, BLACK);

    sprintf(buffer, "X: %d deg", xGlobal - xReference);
    LCD_drawString(5, 90, buffer, WHITE, BLACK);

    sprintf(buffer, "Y: %d deg", yGlobal - yReference);
    LCD_drawString(5, 105, buffer, WHITE, BLACK);

    sprintf(buffer, "Z: %d deg", zGlobal - zReference);
    LCD_drawString(5, 119, buffer, WHITE, BLACK);

    wait_ms(1000);

    // Configure only the two additional analog inputs after calibration.
    PORTD.DIRCLR = PIN0_bm | PIN7_bm;
    PORTD.PIN0CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN7CTRL = PORT_ISC_INPUT_DISABLE_gc;
    uint8_t oldSample = ADC0.SAMPCTRL;
    ADC0.SAMPCTRL = 10;

    // ACTIVE SESSION
    uint16_t caught = 0, dropped = 0;
    unsigned long held[2] = {0, 0};
    unsigned long released = 0, bothHeld = 0, lastDisplay = 0;
    uint8_t active = 0, validContact = 0, qualified = 0;
    uint8_t bent = 0, moved = 0;
    uint8_t contact[2] = {0, 0};
    int dx = 0, dy = 0, dz = 0;

    LCD_setScreen(BLACK);
    LCD_drawString(5, 5, "RELEASE BOTH   ", YELLOW, BLACK);
    LCD_drawString(5, 20, "ATTEMPTS: 0", WHITE, BLACK);
    LCD_drawString(5, 65, "CAUGHT: 0", GREEN, BLACK);
    LCD_drawString(5, 80, "DROPPED: 0", RED, BLACK);
    LCD_drawString(5, 110, "HOLD BOTH TO END", YELLOW, BLACK);

    // Release the start gesture before accepting an attempt.
    while (readADC(ADC_MUXPOS_AIN1_gc) > POINTER_RELEASE ||
           readADC(ADC_MUXPOS_AIN0_gc) > THUMB_RELEASE) {}
    LCD_drawString(5, 5, "READY!         ", GREEN, BLACK);
    previousSampleTime = Timer_getMilliseconds();

    while (1)
    {
        currentTime = Timer_getMilliseconds();
        if (currentTime - previousSampleTime < SAMPLE_TIME) continue;
        previousSampleTime = currentTime;

        // Only contact matters, not how hard the ball is squeezed.
        uint16_t pointer = readADC(ADC_MUXPOS_AIN1_gc);
        uint16_t thumb = readADC(ADC_MUXPOS_AIN0_gc);
        contact[0] = contact[0] ? pointer > POINTER_RELEASE : pointer >= POINTER_CONTACT;
        contact[1] = contact[1] ? thumb > THUMB_RELEASE : thumb >= THUMB_CONTACT;
        uint16_t flex = readADC(ADC_MUXPOS_AIN7_gc);
        uint8_t touching = contact[0] || contact[1];
        uint8_t longHold = 0;
        uint8_t newAttempt = 0;

        // Start each timer BEFORE any LCD drawing or IMU reading.
        for (uint8_t i = 0; i < 2; i++)
        {
            if (!contact[i])
            {
                // Check the completed contact before clearing its timer.
                if (held[i] && currentTime - held[i] >= CONTACT_MS) validContact = 1;
                if (held[i] && currentTime - held[i] >= CATCH_MS && bent && moved) qualified = 1;
                held[i] = 0;
            }
            else
            {
                if (!held[i]) held[i] = currentTime;
                if (currentTime - held[i] >= CONTACT_MS) validContact = 1;
                if (currentTime - held[i] >= CATCH_MS) longHold = 1;
            }
        }

        if (touching && !active)
        {
            active = 1;
            bent = moved = qualified = 0;
            newAttempt = 1;
        }

        // Both FSRs held together for three seconds ends the session.
        if (contact[0] && contact[1])
        {
            if (!bothHeld) bothHeld = currentTime;
            if (currentTime - bothHeld >= HOLD_TIME) break;
        }
        else bothHeld = 0;

        // Read live orientation.
        for (uint8_t n = 0; n < 16; n++)
        {
            fifoResult = IMU_readGyroFIFO(&gzRaw);
            if (fifoResult == 1)
                yaw += ((float)gzRaw - gyroBiasRaw) * 0.00875f / 104.0f;
            if (fifoResult <= 0) break;
        }
        uint8_t imuOK = fifoResult >= 0 && IMU_getAngles(&xAngle, &yAngle, &unusedRate);
        if (imuOK)
        {
            dx = xAngle - xReference;
            if (dx > 180) dx -= 360;
            if (dx < -180) dx += 360;
            dy = yAngle - yReference;
            float rz = yaw - zReference;
            while (rz > 180.0f) rz -= 360.0f;
            while (rz < -180.0f) rz += 360.0f;
            dz = (int)rz;
        }

        if (touching)
        {
            if (released) bent = moved = 0;
            released = 0;
            if (flex <= FLEX_BEND) bent = 1;
            if (imuOK && (abs(dx) >= MOTION_DEG || abs(dy) >= MOTION_DEG ||
                          abs(dz) >= MOTION_DEG)) moved = 1;
            if (longHold && bent && moved) qualified = 1;
        }
        else if (active)
        {
            if (!released) released = currentTime;
            if (currentTime - released >= RELEASE_MS)
            {
                if (qualified || validContact)
                {
                    if (qualified) caught++;
                    else dropped++;
                    LCD_drawString(5, 5, qualified ? "CATCH DETECTED!" : "DROP DETECTED! ",
                                   qualified ? GREEN : RED, BLACK);
                    snprintf(buffer, sizeof(buffer), "ATTEMPTS: %u", (unsigned)(caught + dropped));
                    LCD_drawString(5, 20, buffer, WHITE, BLACK);
                    snprintf(buffer, sizeof(buffer), "CAUGHT: %u", (unsigned)caught);
                    LCD_drawString(5, 65, buffer, GREEN, BLACK);
                    snprintf(buffer, sizeof(buffer), "DROPPED: %u", (unsigned)dropped);
                    LCD_drawString(5, 80, buffer, RED, BLACK);
                }
                else LCD_drawString(5, 5, "READY!         ", GREEN, BLACK);
                active = validContact = qualified = 0;
                released = 0;
            }
        }

        // Update the LCD only after processing sensor timing.
        if (newAttempt) LCD_drawString(5, 5, "ATTEMPT        ", YELLOW, BLACK);
        if (currentTime - lastDisplay >= DISPLAY_MS)
        {
            lastDisplay = currentTime;
            snprintf(buffer, sizeof(buffer), "X:%+4d Y:%+4d", dx, dy);
            LCD_drawString(5, 35, buffer, WHITE, BLACK);
            snprintf(buffer, sizeof(buffer), "Z:%+4d DEG", dz);
            LCD_drawString(5, 50, buffer, WHITE, BLACK);
        }
    }

    // The unfinished attempt used to end the session is not counted.
    ADC0.SAMPCTRL = oldSample;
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
    while (readADC(ADC_MUXPOS_AIN1_gc) > POINTER_RELEASE ||
           readADC(ADC_MUXPOS_AIN0_gc) > THUMB_RELEASE);
    }
}
