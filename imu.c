
#define F_CPU 4000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <math.h>
#include "imu.h"

#define WHO_AM_I       0x0F
#define CTRL1_XL       0x10
#define CTRL2_G        0x11
#define OUTX_L_G       0x22
#define OUTX_L_A       0x28

#define PI 3.14159265

static unsigned char imuAddress = 0x6A;

// Current orientation
static float currentX = 0;
static float currentY = 0;
static float currentZ = 0;

// Session start orientation
static float startX = 0;
static float startY = 0;
static float startZ = 0;

// Ball contact orientation
static float contactX = 0;
static float contactY = 0;
static float contactZ = 0;

static void I2C_init(void)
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
             (TWI_WIF_bm | TWI_BUSERR_bm |
              TWI_ARBLOST_bm)))
    {
        if (--timeout == 0)
            return 0;
    }

    if (TWI0.MSTATUS &
        (TWI_BUSERR_bm | TWI_ARBLOST_bm |
         TWI_RXACK_bm))
        return 0;

    return 1;
}

static int I2C_waitRead(void)
{
    unsigned int timeout = 60000;

    while (!(TWI0.MSTATUS &
             (TWI_RIF_bm | TWI_BUSERR_bm |
              TWI_ARBLOST_bm)))
    {
        if (--timeout == 0)
            return 0;
    }

    if (TWI0.MSTATUS &
        (TWI_BUSERR_bm | TWI_ARBLOST_bm))
        return 0;

    return 1;
}

static void I2C_stop(void)
{
    TWI0.MCTRLB = TWI_MCMD_STOP_gc;
}

static int IMU_write(unsigned char reg,
                     unsigned char value)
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

static int IMU_read(unsigned char reg,
                    unsigned char *value)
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

    TWI0.MCTRLB =
        TWI_ACKACT_bm | TWI_MCMD_STOP_gc;

    return 1;

error:
    I2C_stop();
    return 0;
}

static int IMU_readAxis(unsigned char reg,
                        int *result)
{
    unsigned char low;
    unsigned char high;

    if (!IMU_read(reg, &low))
        return 0;

    if (!IMU_read(reg + 1, &high))
        return 0;

    *result = (int)(short)(
        ((unsigned int)high << 8) | low
    );

    return 1;
}

uint8_t IMU_init(void)
{
    unsigned char id;

    I2C_init();

    imuAddress = 0x6A;

    if (!IMU_read(WHO_AM_I, &id))
    {
        imuAddress = 0x6B;

        if (!IMU_read(WHO_AM_I, &id))
            return 0;
    }

    if (id != 0x6C)
        return 0;

    if (!IMU_write(CTRL1_XL, 0x40))
        return 0;

    if (!IMU_write(CTRL2_G, 0x40))
        return 0;

    currentX = 0;
    currentY = 0;
    currentZ = 0;

    _delay_ms(100);

    return 1;
}

uint8_t IMU_update(void)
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

    currentX = atan2((float)ay, (float)az)
               * 180.0 / PI;

    currentY = atan2(-(float)ax,
                     sqrt((float)ay * ay +
                          (float)az * az))
               * 180.0 / PI;

    // Assumes IMU_update() runs every 100 ms
    currentZ += (gz * 0.00875) * 0.1;

    return 1;
}

void IMU_setReference(void)
{
    startX = currentX;
    startY = currentY;
    startZ = currentZ;
}

void IMU_saveContact(void)
{
    contactX = currentX;
    contactY = currentY;
    contactZ = currentZ;
}


float IMU_getStartX(void)
{
    return startX;
}

float IMU_getStartY(void)
{
    return startY;
}

float IMU_getStartZ(void)
{
    return startZ;
}


float IMU_getContactX(void)
{
    return contactX;
}

float IMU_getContactY(void)
{
    return contactY;
}

float IMU_getContactZ(void)
{
    return contactZ;
}


float IMU_getChangeX(void)
{
    float change = contactX - startX;

    if (change > 180)
        change -= 360;

    if (change < -180)
        change += 360;

    return change;
}

float IMU_getChangeY(void)
{
    return contactY - startY;
}

float IMU_getChangeZ(void)
{
    return contactZ - startZ;
}
