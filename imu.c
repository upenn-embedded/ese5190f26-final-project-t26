
#ifndef F_CPU
#define F_CPU 4000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>

#include "imu.h"

// ---------------- LSM6DSO REGISTERS ----------------

#define WHO_AM_I          0x0F
#define CTRL1_XL          0x10
#define CTRL2_G           0x11
#define CTRL3_C           0x12

#define OUTX_L_G          0x22
#define OUTX_L_A          0x28

#define FIFO_CTRL3        0x09
#define FIFO_CTRL4        0x0A

#define FIFO_STATUS1      0x3A
#define FIFO_STATUS2      0x3B

#define FIFO_DATA_OUT_TAG 0x78

#define GYRO_FIFO_TAG     0x01

#define PI 3.14159265

#define GYRO_SENSITIVITY  0.00875f
#define GYRO_ODR          104.0f
#define GYRO_CAL_SAMPLES  104

static unsigned char imuAddress = 0x6A;

// UART function implemented in main.c.
// UART is disabled because PB0 belongs to the LCD.

void UART_sendString(char *str);

// ---------------- I2C FUNCTION DECLARATIONS ----------------

static int I2C_waitWrite(void);
static int I2C_waitRead(void);
static void I2C_stop(void);

static int IMU_read(unsigned char reg, unsigned char *value);
static int IMU_write(unsigned char reg, unsigned char value);

static int IMU_readMulti(
    unsigned char reg,
    unsigned char *data,
    unsigned char length
);

static int IMU_readAxis(unsigned char reg, int *result);

// ---------------- I2C ----------------

void I2C_init(void)
{
    PORTA.DIRCLR = PIN2_bm | PIN3_bm;

    PORTA.PIN2CTRL = PORT_PULLUPEN_bm;
    PORTA.PIN3CTRL = PORT_PULLUPEN_bm;

    TWI0.MBAUD = 15;
    TWI0.MCTRLA = TWI_ENABLE_bm;
    TWI0.MSTATUS = TWI_BUSSTATE_IDLE_gc;
}

static int I2C_waitWrite(void)
{
    unsigned int timeout = 60000;

    while (!(TWI0.MSTATUS &
        (TWI_WIF_bm | TWI_BUSERR_bm | TWI_ARBLOST_bm)))
    {
        if (--timeout == 0)
            return 0;
    }

    if (TWI0.MSTATUS &
        (TWI_BUSERR_bm | TWI_ARBLOST_bm | TWI_RXACK_bm))
        return 0;

    return 1;
}

static int I2C_waitRead(void)
{
    unsigned int timeout = 60000;

    while (!(TWI0.MSTATUS &
        (TWI_RIF_bm | TWI_BUSERR_bm | TWI_ARBLOST_bm)))
    {
        if (--timeout == 0)
            return 0;
    }

    if (TWI0.MSTATUS & (TWI_BUSERR_bm | TWI_ARBLOST_bm))
        return 0;

    return 1;
}

static void I2C_stop(void)
{
    TWI0.MCTRLB = TWI_MCMD_STOP_gc;
}

// ---------------- IMU REGISTER ACCESS ----------------

static int IMU_write(unsigned char reg, unsigned char value)
{
    TWI0.MADDR = (imuAddress << 1);

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = reg;

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = value;

    if (!I2C_waitWrite())
        goto error;

    I2C_stop();

    return 1;

error:
    I2C_stop();
    return 0;
}

static int IMU_read(unsigned char reg, unsigned char *value)
{
    TWI0.MADDR = (imuAddress << 1);

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = reg;

    if (!I2C_waitWrite())
        goto error;

    TWI0.MADDR = (imuAddress << 1) | 1;

    if (!I2C_waitRead())
        goto error;

    *value = TWI0.MDATA;

    TWI0.MCTRLB = TWI_ACKACT_bm | TWI_MCMD_STOP_gc;

    return 1;

error:
    I2C_stop();
    return 0;
}

// Read multiple bytes in one I2C transaction.
// FIFO data automatically wraps from the last data byte
// back to the next FIFO tag.

static int IMU_readMulti(
    unsigned char reg,
    unsigned char *data,
    unsigned char length
)
{
    unsigned char i;

    if (length == 0)
        return 0;

    TWI0.MADDR = (imuAddress << 1);

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = reg;

    if (!I2C_waitWrite())
        goto error;

    TWI0.MADDR = (imuAddress << 1) | 1;

    for (i = 0; i < length; i++)
    {
        if (!I2C_waitRead())
            goto error;

        data[i] = TWI0.MDATA;

        if (i == length - 1)
        {
            TWI0.MCTRLB =
                TWI_ACKACT_bm | TWI_MCMD_STOP_gc;
        }
        else
        {
            TWI0.MCTRLB = TWI_MCMD_RECVTRANS_gc;
        }
    }

    return 1;

error:
    I2C_stop();
    return 0;
}

// ---------------- IMU ----------------

int IMU_init(void)
{
    unsigned char id;

    imuAddress = 0x6A;

    if (!IMU_read(WHO_AM_I, &id))
    {
        imuAddress = 0x6B;

        if (!IMU_read(WHO_AM_I, &id))
            return 0;
    }

    if (id != 0x6C)
        return 0;

    // Enable block-data update and register auto-increment.
    if (!IMU_write(CTRL3_C, 0x44))
        return 0;

    // Reset FIFO into bypass mode.
    if (!IMU_write(FIFO_CTRL4, 0x00))
        return 0;

    // Accelerometer: 104 Hz, +/- 2g.
    if (!IMU_write(CTRL1_XL, 0x40))
        return 0;

    // Gyroscope: 104 Hz, +/- 250 dps.
    if (!IMU_write(CTRL2_G, 0x40))
        return 0;

    // Batch gyroscope data at 104 Hz.
    // BDR_GY = 0100, BDR_XL = 0000.
    if (!IMU_write(FIFO_CTRL3, 0x40))
        return 0;

    // Continuous FIFO mode.
    if (!IMU_write(FIFO_CTRL4, 0x06))
        return 0;

    _delay_ms(100);

    return 1;
}

// ---------------- FIFO READING ----------------

int IMU_readGyroFIFO(int *gzRaw)
{
    unsigned char status1;
    unsigned char status2;

    unsigned char fifoData[7];

    unsigned int fifoCount;

    unsigned char tag;

    // Read STATUS1 first, then STATUS2.
    if (!IMU_read(FIFO_STATUS1, &status1))
        return -1;

    if (!IMU_read(FIFO_STATUS2, &status2))
        return -1;

    fifoCount =
        ((unsigned int)(status2 & 0x03) << 8) |
        status1;

    if (fifoCount == 0)
        return 0;

    // Read one complete seven-byte FIFO record.
    if (!IMU_readMulti(
        FIFO_DATA_OUT_TAG,
        fifoData,
        7))
        return -1;

    // Sensor identifier occupies the upper five bits.
    tag = fifoData[0] >> 3;

    // Only process gyroscope records.
    if (tag != GYRO_FIFO_TAG)
        return 2;

    // Z-axis data are bytes 5 and 6.
    *gzRaw = (int)(int16_t)(
        ((unsigned int)fifoData[6] << 8) |
        fifoData[5]
    );

    return 1;
}

// ---------------- GYROSCOPE CALIBRATION ----------------

int IMU_calibrateGyroZ(float *biasRaw)
{
    unsigned int collected = 0;

    long sum = 0;

    int gzRaw;
    int result;

    while (collected < GYRO_CAL_SAMPLES)
    {
        result = IMU_readGyroFIFO(&gzRaw);

        if (result == 1)
        {
            sum += gzRaw;
            collected++;
        }
        else if (result < 0)
        {
            return 0;
        }
        else
        {
            // Wait briefly for another sensor sample.
            _delay_ms(1);
        }
    }

    *biasRaw = (float)sum / GYRO_CAL_SAMPLES;

    return 1;
}

// ---------------- ACCELEROMETER ANGLES ----------------

static int IMU_readAxis(unsigned char reg, int *result)
{
    unsigned char low;
    unsigned char high;

    if (!IMU_read(reg, &low))
        return 0;

    if (!IMU_read(reg + 1, &high))
        return 0;

    *result = (int)(int16_t)(
        ((unsigned int)high << 8) | low
    );

    return 1;
}

int IMU_getAngles(int *xAngle, int *yAngle, float *zRate)
{
    int ax, ay, az, gz;

    if (!IMU_readAxis(OUTX_L_A, &ax))
        return 0;

    if (!IMU_readAxis(OUTX_L_A + 2, &ay))
        return 0;

    if (!IMU_readAxis(OUTX_L_A + 4, &az))
        return 0;

    if (!IMU_readAxis(OUTX_L_G + 4, &gz))
        return 0;

    float roll =
        atan2((float)ay, (float)az) * 180.0 / PI;

    float pitch =
        atan2(
            -(float)ax,
            sqrt((float)ay * ay + (float)az * az)
        ) * 180.0 / PI;

    *xAngle = (int)roll;
    *yAngle = (int)pitch;
    *zRate = gz * GYRO_SENSITIVITY;

    return 1;
}


/** 
#ifndef F_CPU
#define F_CPU 4000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>

#include "imu.h"

// ---------------- LSM6DSO REGISTERS ----------------

#define WHO_AM_I          0x0F
#define CTRL1_XL          0x10
#define CTRL2_G           0x11
#define CTRL3_C           0x12

#define OUTX_L_G          0x22
#define OUTX_L_A          0x28

#define FIFO_CTRL3        0x09
#define FIFO_CTRL4        0x0A

#define FIFO_STATUS1      0x3A
#define FIFO_STATUS2      0x3B

#define FIFO_DATA_OUT_TAG 0x78

#define GYRO_FIFO_TAG     0x01

#define PI 3.14159265

#define GYRO_SENSITIVITY  0.00875f
#define GYRO_ODR          104.0f
#define GYRO_CAL_SAMPLES  104

#define IMU_INIT_RETRIES  5

static unsigned char imuAddress = 0x6A;

// UART function implemented in main.c.
// UART is disabled because PB0 belongs to the LCD.

void UART_sendString(char *str);

// ---------------- I2C FUNCTION DECLARATIONS ----------------

static int I2C_waitWrite(void);
static int I2C_waitRead(void);
static void I2C_stop(void);

static int IMU_read(unsigned char reg, unsigned char *value);
static int IMU_write(unsigned char reg, unsigned char value);

static int IMU_readMulti(
    unsigned char reg,
    unsigned char *data,
    unsigned char length
);

static int IMU_readAxis(unsigned char reg, int *result);

// ---------------- I2C ----------------

void I2C_init(void)
{
    // Disable I2C before reinitializing.
    TWI0.MCTRLA = 0;

    PORTA.DIRCLR = PIN2_bm | PIN3_bm;

    PORTA.PIN2CTRL = PORT_PULLUPEN_bm;
    PORTA.PIN3CTRL = PORT_PULLUPEN_bm;

    // Allow SDA and SCL to settle.
    _delay_ms(10);

    // Slower I2C clock for improved reliability.
    // Approximately 50 kHz with a 4 MHz clock.
    TWI0.MBAUD = 35;

    TWI0.MCTRLA = TWI_ENABLE_bm;

    // Clear previous errors and initialize bus state.
    TWI0.MSTATUS = TWI_BUSERR_bm |
                   TWI_ARBLOST_bm |
                   TWI_BUSSTATE_IDLE_gc;

    _delay_ms(10);
}

static int I2C_waitWrite(void)
{
    unsigned int timeout = 60000;

    while (!(TWI0.MSTATUS &
        (TWI_WIF_bm | TWI_BUSERR_bm | TWI_ARBLOST_bm)))
    {
        if (--timeout == 0)
            return 0;
    }

    if (TWI0.MSTATUS &
        (TWI_BUSERR_bm | TWI_ARBLOST_bm | TWI_RXACK_bm))
        return 0;

    return 1;
}

static int I2C_waitRead(void)
{
    unsigned int timeout = 60000;

    while (!(TWI0.MSTATUS &
        (TWI_RIF_bm | TWI_BUSERR_bm | TWI_ARBLOST_bm)))
    {
        if (--timeout == 0)
            return 0;
    }

    if (TWI0.MSTATUS & (TWI_BUSERR_bm | TWI_ARBLOST_bm))
        return 0;

    return 1;
}

static void I2C_stop(void)
{
    TWI0.MCTRLB = TWI_MCMD_STOP_gc;
}

// ---------------- IMU REGISTER ACCESS ----------------

static int IMU_write(unsigned char reg, unsigned char value)
{
    TWI0.MADDR = (imuAddress << 1);

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = reg;

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = value;

    if (!I2C_waitWrite())
        goto error;

    I2C_stop();

    return 1;

error:
    I2C_stop();
    return 0;
}

static int IMU_read(unsigned char reg, unsigned char *value)
{
    TWI0.MADDR = (imuAddress << 1);

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = reg;

    if (!I2C_waitWrite())
        goto error;

    TWI0.MADDR = (imuAddress << 1) | 1;

    if (!I2C_waitRead())
        goto error;

    *value = TWI0.MDATA;

    TWI0.MCTRLB = TWI_ACKACT_bm | TWI_MCMD_STOP_gc;

    return 1;

error:
    I2C_stop();
    return 0;
}

// Read multiple bytes in one I2C transaction.
// FIFO data automatically wraps from the last data byte
// back to the next FIFO tag.

static int IMU_readMulti(
    unsigned char reg,
    unsigned char *data,
    unsigned char length
)
{
    unsigned char i;

    if (length == 0)
        return 0;

    TWI0.MADDR = (imuAddress << 1);

    if (!I2C_waitWrite())
        goto error;

    TWI0.MDATA = reg;

    if (!I2C_waitWrite())
        goto error;

    TWI0.MADDR = (imuAddress << 1) | 1;

    for (i = 0; i < length; i++)
    {
        if (!I2C_waitRead())
            goto error;

        data[i] = TWI0.MDATA;

        if (i == length - 1)
        {
            TWI0.MCTRLB =
                TWI_ACKACT_bm | TWI_MCMD_STOP_gc;
        }
        else
        {
            TWI0.MCTRLB = TWI_MCMD_RECVTRANS_gc;
        }
    }

    return 1;

error:
    I2C_stop();
    return 0;
}

// ---------------- IMU ----------------

int IMU_init(void)
{
    unsigned char id;
    unsigned char found;

    // Allow the IMU to stabilize before communication.
    _delay_ms(500);

    // Retry initialization up to five times.
    for (uint8_t attempt = 0;
         attempt < IMU_INIT_RETRIES;
         attempt++)
    {
        found = 0;
        id = 0;

        // Reset I2C communication before each attempt.
        I2C_init();

        _delay_ms(100);

        // Check first possible IMU address.
        imuAddress = 0x6A;

        if (IMU_read(WHO_AM_I, &id))
        {
            if (id == 0x6C)
            {
                found = 1;
            }
        }

        // Check second possible IMU address.
        if (!found)
        {
            I2C_init();

            imuAddress = 0x6B;
            id = 0;

            if (IMU_read(WHO_AM_I, &id))
            {
                if (id == 0x6C)
                {
                    found = 1;
                }
            }
        }

        // Retry if neither address responds correctly.
        if (!found)
        {
            _delay_ms(100);
            continue;
        }

        // Enable block-data update and register auto-increment.
        if (!IMU_write(CTRL3_C, 0x44))
            continue;

        // Reset FIFO into bypass mode.
        if (!IMU_write(FIFO_CTRL4, 0x00))
            continue;

        // Accelerometer: 104 Hz, +/- 2g.
        if (!IMU_write(CTRL1_XL, 0x40))
            continue;

        // Gyroscope: 104 Hz, +/- 250 dps.
        if (!IMU_write(CTRL2_G, 0x40))
            continue;

        // Batch gyroscope data at 104 Hz.
        // BDR_GY = 0100, BDR_XL = 0000.
        if (!IMU_write(FIFO_CTRL3, 0x40))
            continue;

        // Continuous FIFO mode.
        if (!IMU_write(FIFO_CTRL4, 0x06))
            continue;

        _delay_ms(100);

        // IMU successfully initialized.
        return 1;
    }

    // All initialization attempts failed.
    return 0;
}

// ---------------- FIFO READING ----------------

int IMU_readGyroFIFO(int *gzRaw)
{
    unsigned char status1;
    unsigned char status2;

    unsigned char fifoData[7];

    unsigned int fifoCount;

    unsigned char tag;

    // Read STATUS1 first, then STATUS2.
    if (!IMU_read(FIFO_STATUS1, &status1))
        return -1;

    if (!IMU_read(FIFO_STATUS2, &status2))
        return -1;

    fifoCount =
        ((unsigned int)(status2 & 0x03) << 8) |
        status1;

    if (fifoCount == 0)
        return 0;

    // Read one complete seven-byte FIFO record.
    if (!IMU_readMulti(
        FIFO_DATA_OUT_TAG,
        fifoData,
        7))
        return -1;

    // Sensor identifier occupies the upper five bits.
    tag = fifoData[0] >> 3;

    // Only process gyroscope records.
    if (tag != GYRO_FIFO_TAG)
        return 2;

    // Z-axis data are bytes 5 and 6.
    *gzRaw = (int)(int16_t)(
        ((unsigned int)fifoData[6] << 8) |
        fifoData[5]
    );

    return 1;
}

// ---------------- GYROSCOPE CALIBRATION ----------------

int IMU_calibrateGyroZ(float *biasRaw)
{
    unsigned int collected = 0;

    long sum = 0;

    int gzRaw;
    int result;

    while (collected < GYRO_CAL_SAMPLES)
    {
        result = IMU_readGyroFIFO(&gzRaw);

        if (result == 1)
        {
            sum += gzRaw;
            collected++;
        }
        else if (result < 0)
        {
            return 0;
        }
        else
        {
            // Wait briefly for another sensor sample.
            _delay_ms(1);
        }
    }

    *biasRaw = (float)sum / GYRO_CAL_SAMPLES;

    return 1;
}

// ---------------- ACCELEROMETER ANGLES ----------------

static int IMU_readAxis(unsigned char reg, int *result)
{
    unsigned char low;
    unsigned char high;

    if (!IMU_read(reg, &low))
        return 0;

    if (!IMU_read(reg + 1, &high))
        return 0;

    *result = (int)(int16_t)(
        ((unsigned int)high << 8) | low
    );

    return 1;
}

int IMU_getAngles(int *xAngle, int *yAngle, float *zRate)
{
    int ax, ay, az, gz;

    if (!IMU_readAxis(OUTX_L_A, &ax))
        return 0;

    if (!IMU_readAxis(OUTX_L_A + 2, &ay))
        return 0;

    if (!IMU_readAxis(OUTX_L_A + 4, &az))
        return 0;

    if (!IMU_readAxis(OUTX_L_G + 4, &gz))
        return 0;

    float roll =
        atan2((float)ay, (float)az) * 180.0 / PI;

    float pitch =
        atan2(
            -(float)ax,
            sqrt((float)ay * ay + (float)az * az)
        ) * 180.0 / PI;

    *xAngle = (int)roll;
    *yAngle = (int)pitch;
    *zRate = gz * GYRO_SENSITIVITY;

    return 1;
}
    */
