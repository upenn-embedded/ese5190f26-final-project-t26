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

#define THUMB_ADC ADC_MUXPOS_AIN0_gc
#define CONTACT_ON 500
#define CONTACT_OFF 350
#define BEND_RAW 1850
#define CATCH_HOLD_MS 500
#define END_HOLD_MS 3000
#define MOTION_DEG 15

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

static int relativeAngle(int angle, int reference)
{
    long d = (long)angle - reference;
    while (d > 180) d -= 360;
    while (d < -180) d += 360;
    return (int)d;
}

static uint16_t readAnalog(uint8_t channel)
{
    ADC0.MUXPOS = channel;
    for (uint8_t i = 0; i < 2; i++) {
        ADC0.INTFLAGS = ADC_RESRDY_bm;
        ADC0.COMMAND = ADC_STCONV_bm;
        while (!(ADC0.INTFLAGS & ADC_RESRDY_bm));
    }
    return ADC0.RES;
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

    // ORIGINAL START SCREEN
    if (firstSession) {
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

    } else {
        // Only require pointer release after ending a session.
        ADC0.SAMPCTRL = 0;
        Fingertip_init();
        do {
            Fingertip_update();
            _delay_ms(10);
        } while (Fingertip_isContact(POINTER_FINGER));
    }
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
                displayCountdown(remaining, 115);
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
                LCD_drawString(COUNTDOWN_X, 115, " ", WHITE, BLACK);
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
    LCD_drawString(5, 120, buffer, WHITE, BLACK);

    wait_ms(1000);
    // Configure additional ADC inputs only after original calibration.
    PORTD.DIRCLR = PIN0_bm | PIN7_bm;
    PORTD.PIN0CTRL = PORT_ISC_INPUT_DISABLE_gc;
    PORTD.PIN7CTRL = PORT_ISC_INPUT_DISABLE_gc;
    ADC0.SAMPCTRL = 10;
    // ACTIVE SESSION
    uint16_t caught = 0, dropped = 0;
    uint8_t armed = 0, active = 0, grip = 0, both = 0;
    uint8_t qualified = 0, moved = 0;
    unsigned long gripStart = 0, bothStart = 0, releaseStart = 0;
    unsigned long attemptStart = 0, lastDisplay = 0;
    uint8_t releasing = 0;
    int dx = 0, dy = 0, dz = 0, eventX = 0, eventY = 0, eventZ = 0;
    LCD_setScreen(BLACK);
    LCD_drawString(5, 5, "READY!", GREEN, BLACK);
    LCD_drawString(5, 20, "ATTEMPTS: 0", WHITE, BLACK);
    LCD_drawString(5, 100, "STRAIGHT PINCH 3 SEC", YELLOW, BLACK);
    previousSampleTime = Timer_getMilliseconds();
    while (1)
    {
        do {
            fifoResult = IMU_readGyroFIFO(&gzRaw);
            if (fifoResult == 1)
                yaw += ((float)gzRaw - gyroBiasRaw) * 0.00875f / 104.0f;
        } while (fifoResult > 0);
        currentTime = Timer_getMilliseconds();
        if (currentTime - previousSampleTime < 20) continue;
        previousSampleTime = currentTime;
        if (fifoResult < 0 || !IMU_getAngles(&xAngle, &yAngle, &unusedRate)) {
            LCD_drawString(5, 5, "IMU READ ERROR     ", RED, BLACK);
            active = armed = grip = both = releasing = 0;
            continue;
        }
        dx = relativeAngle(xAngle, xReference);
        dy = relativeAngle(yAngle, yReference);
        float relativeYaw = yaw - zReference;
        while (relativeYaw > 180.0f) relativeYaw -= 360.0f;
        while (relativeYaw < -180.0f) relativeYaw += 360.0f;
        dz = (int)relativeYaw;
        uint16_t pointer = Fingertip_read(POINTER_FINGER);
        uint16_t thumb = readAnalog(THUMB_ADC);
        uint16_t flex = readAnalog(ADC_MUXPOS_AIN7_gc);
        uint8_t contact = pointer > CONTACT_ON || thumb > CONTACT_ON;
        uint8_t released = pointer < CONTACT_OFF && thumb < CONTACT_OFF;
        uint8_t two = pointer > CONTACT_ON && thumb > CONTACT_ON;
        uint8_t bent = flex <= BEND_RAW;
        uint8_t motion = abs(dx) >= MOTION_DEG || abs(dy) >= MOTION_DEG || abs(dz) >= MOTION_DEG;
        if (!armed) { if (released) armed = 1; }
        // A straight-finger pinch is the stop gesture.
        if (armed && two && !bent && !qualified) {
            if (!both) { both = 1; bothStart = currentTime; }
            if (currentTime - bothStart >= END_HOLD_MS) break;
        } else both = 0;
        if (armed && !active && contact && !both) {
            active = 1; qualified = grip = releasing = 0;
            moved = motion; attemptStart = currentTime;
            eventX = dx; eventY = dy; eventZ = dz;
        }
        if (active) {
            if (motion) moved = 1;
            if (!qualified && abs(dx)+abs(dy)+abs(dz) > abs(eventX)+abs(eventY)+abs(eventZ)) {
                eventX = dx; eventY = dy; eventZ = dz;
            }
            if (two && bent) {
                if (!grip) { grip = 1; gripStart = currentTime; }
                if (!qualified && currentTime - gripStart >= CATCH_HOLD_MS) {
                    qualified = 1;
                    caught++;
                    eventX = dx; eventY = dy; eventZ = dz;
                    sprintf(buffer, "ATTEMPTS: %u", (unsigned)(caught+dropped));
                    LCD_drawString(5, 20, buffer, WHITE, BLACK);
                    sprintf(buffer, "X:%+4d Y:%+4d", eventX, eventY);
                    LCD_drawString(5, 40, buffer, WHITE, BLACK);
                    sprintf(buffer, "Z:%+4d DEG", eventZ);
                    LCD_drawString(5, 55, buffer, WHITE, BLACK);
                    LCD_drawString(5, 5, "CATCH DETECTED!    ", GREEN, BLACK);
                }
            } else grip = 0;
            if (released) {
                if (!releasing) { releasing = 1; releaseStart = currentTime; }
                if (currentTime - releaseStart >= 100) {
                    if (!qualified && moved && currentTime - attemptStart >= 100) {
                        dropped++;
                        LCD_drawString(5, 5, qualified ? "CATCH DETECTED!    " : "DROP DETECTED!     ", qualified ? GREEN : RED, BLACK);
                        sprintf(buffer, "ATTEMPTS: %u", (unsigned)(caught+dropped));
                        LCD_drawString(5, 20, buffer, WHITE, BLACK);
                        sprintf(buffer, "X:%+4d Y:%+4d", eventX, eventY);
                        LCD_drawString(5, 40, buffer, WHITE, BLACK);
                        sprintf(buffer, "Z:%+4d DEG     ", eventZ);
                        LCD_drawString(5, 55, buffer, WHITE, BLACK);
                    }
                    active = qualified = grip = releasing = 0;
                }
            } else releasing = 0;
        }
        if (currentTime - lastDisplay >= 250) {
            lastDisplay = currentTime;
            sprintf(buffer, "NOW X:%+4d Y:%+4d", dx, dy);
            LCD_drawString(5, 75, buffer, WHITE, BLACK);
            sprintf(buffer, "NOW Z:%+4d", dz);
            LCD_drawString(5, 85, buffer, WHITE, BLACK);
        }
    }
    LCD_setScreen(BLACK);
    LCD_drawString(5, 5, "SESSION ENDED", CYAN, BLACK);
    sprintf(buffer, "ATTEMPTS: %u", (unsigned)(caught+dropped));
    LCD_drawString(5, 25, buffer, WHITE, BLACK);
    sprintf(buffer, "CAUGHT: %u/%u", caught, (unsigned)(caught+dropped));
    LCD_drawString(5, 45, buffer, GREEN, BLACK);
    sprintf(buffer, "DROPPED: %u/%u", dropped, (unsigned)(caught+dropped));
    LCD_drawString(5, 65, buffer, RED, BLACK);
    LCD_drawString(5, 90, "PRESS POINTER 3 SEC", YELLOW, BLACK);
    LCD_drawString(5, 105, "FOR NEW SESSION", YELLOW, BLACK);
    }
}

