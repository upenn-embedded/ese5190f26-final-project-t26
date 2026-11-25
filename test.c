#define F_CPU 4000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>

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
#define CONTACT_DELTA 15
#define RELEASE_DELTA 8
#define CATCH_MS 500
#define MOTION_DEG 10
#define FLEX_BEND 2450
#define RELEASE_MS 50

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
    uint8_t armed = 0, active = 0, qualified = 0;
    uint8_t p = 0, t = 0, releasing = 0, stopping = 0;
    uint8_t countdown = 0, line = 0;
    unsigned long releaseStart = 0, stopStart = 0;
    unsigned long gripStart = 0;
    uint8_t gripping = 0, moved = 0, flexSeen = 0;
    int startX = 0, startY = 0, startZ = 0;
    unsigned long lastDisplay = 0, lastIMU = 0;
    int lastX = 32767, lastY = 32767, lastZ = 32767;
    int dx = 0, dy = 0, dz = 0;
    char *status = "READY!         ";
    uint16_t statusColor = GREEN;

    LCD_setScreen(BLACK);
    LCD_drawString(5, 5, "RELEASE BOTH   ", statusColor, BLACK);
    LCD_drawString(5, 20, "ATTEMPTS: 0", WHITE, BLACK);
    LCD_drawString(5, 110, "HOLD BOTH TO END", YELLOW, BLACK);
    // Keep both FSRs untouched while measuring resting values.
    wait_ms(1000);
    uint32_t pointerSum = 0, thumbSum = 0;
    for (uint8_t i = 0; i < 32; i++)
    {
        pointerSum += readADC(ADC_MUXPOS_AIN1_gc);
        thumbSum += readADC(ADC_MUXPOS_AIN0_gc);
        _delay_ms(5);
    }
    uint16_t pointerBase = pointerSum / 32;
    uint16_t thumbBase = thumbSum / 32;
    previousSampleTime = Timer_getMilliseconds();

    while (1)
    {
        currentTime = Timer_getMilliseconds();
        if (currentTime - previousSampleTime < 5)
            continue;
        previousSampleTime = currentTime;

        // Read only the three connected sensors.
        uint16_t pointer = readADC(ADC_MUXPOS_AIN1_gc);
        uint16_t thumb = readADC(ADC_MUXPOS_AIN0_gc);
        uint16_t flex = readADC(ADC_MUXPOS_AIN7_gc);

        // Separate press and release thresholds prevent flickering.
        p = pointer >= pointerBase + (p ? RELEASE_DELTA : CONTACT_DELTA);
        t = thumb >= thumbBase + (t ? RELEASE_DELTA : CONTACT_DELTA);
        uint8_t bent = flex <= FLEX_BEND;

        // Release both sensors once after calibration.
        if (!armed && !p && !t)
        {
            armed = 1;
            LCD_drawString(5, 5, status, statusColor, BLACK);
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
                LCD_drawString(5, 110, buffer, YELLOW, BLACK);
            }
        }
        else
        {
            stopping = 0;
            if (countdown)
            {
                countdown = 0;
                LCD_drawString(5, 110, "HOLD BOTH TO END", YELLOW, BLACK);
            }
        }

        // CATCH / DROP DETECTION
        if (armed)
        {
            if (!active && (p || t))
            {
                active = 1;
                qualified = 0;
                releasing = 0;
                gripping = moved = flexSeen = 0;
                startX = dx; startY = dy; startZ = dz;
            }

            if (active)
            {
                // Both FSRs must remain in contact for 500 ms.
                if (p && t)
                {
                    if (!gripping)
                    {
                        gripping = 1;
                        gripStart = currentTime;
                        moved = flexSeen = 0;
                    }
                    if (bent) flexSeen = 1;
                    int mx = dx - startX, my = dy - startY, mz = dz - startZ;
                    if (mx > 180) mx -= 360;
                    if (mx < -180) mx += 360;
                    if (mz > 180) mz -= 360;
                    if (mz < -180) mz += 360;
                    if (mx >= MOTION_DEG || mx <= -MOTION_DEG ||
                        my >= MOTION_DEG || my <= -MOTION_DEG ||
                        mz >= MOTION_DEG || mz <= -MOTION_DEG) moved = 1;
                    if (currentTime - gripStart >= CATCH_MS && flexSeen && moved)
                        qualified = 1;
                }
                else gripping = 0;

                // Count once, after both FSRs are released.
                if (!p && !t)
                {
                    if (!releasing)
                    {
                        releasing = 1;
                        releaseStart = currentTime;
                    }
                    if (currentTime - releaseStart >= RELEASE_MS)
                    {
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

                        // Show the result immediately instead of waiting for LCD rotation.
                        LCD_drawString(5, 5, status, statusColor, BLACK);
                        snprintf(buffer, sizeof(buffer), "ATTEMPTS: %5u",
                                 (unsigned)(caught + dropped));
                        LCD_drawString(5, 20, buffer, WHITE, BLACK);
                    }
                }
                else releasing = 0;
            }
        }

        // Continue IMU orientation without blocking catch detection
        // when a transaction returns an error.
        if (currentTime - lastIMU >= 50)
        {
            lastIMU = currentTime;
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
            }
        }

        // Update one LCD line at a time. No clearing on catch/drop.
        if (currentTime - lastDisplay >= 20)
        {
            lastDisplay = currentTime;
            if (line == 0 && (dx != lastX || dy != lastY))
            {
                snprintf(buffer, sizeof(buffer), "X:%+4d Y:%+4d", dx, dy);
                LCD_drawString(5, 35, buffer, WHITE, BLACK);
                lastX = dx;
                lastY = dy;
            }
            else if (line == 1 && dz != lastZ)
            {
                snprintf(buffer, sizeof(buffer), "Z:%+4d DEG", dz);
                LCD_drawString(5, 50, buffer, WHITE, BLACK);
                lastZ = dz;
            }
            line = (line + 1) % 2;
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
    while (readADC(ADC_MUXPOS_AIN1_gc) >= pointerBase + RELEASE_DELTA ||
           readADC(ADC_MUXPOS_AIN0_gc) >= thumbBase + RELEASE_DELTA);
    }
}