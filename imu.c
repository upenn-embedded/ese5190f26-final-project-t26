
#define F_CPU 4000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <math.h>

// LSM6DSO registers
#define WHO_AM_I       0x0F
#define CTRL1_XL       0x10
#define CTRL2_G        0x11
#define OUTX_L_G       0x22
#define OUTX_L_A       0x28

#define PI 3.14159265

unsigned char imuAddress = 0x6A;

// Function declarations
void UART_init(void);
void UART_sendChar(char data);
void UART_sendString(char *str);

void I2C_init(void);
int I2C_waitWrite(void);
int I2C_waitRead(void);
void I2C_stop(void);

int IMU_read(unsigned char reg, unsigned char *value);
int IMU_write(unsigned char reg, unsigned char value);
int IMU_init(void);
int IMU_readAxis(unsigned char reg, int *result);
int IMU_getAngles(int *xAngle, int *yAngle, float *zRate);

// ---------------- UART ----------------

void UART_init(void)
{
    PORTB.DIRSET = PIN0_bm;
    USART3.BAUD = 1667;
    USART3.CTRLC = USART_CHSIZE_8BIT_gc;
    USART3.CTRLB = USART_TXEN_bm;
}

void UART_sendChar(char data)
{
    while (!(USART3.STATUS & USART_DREIF_bm));
    USART3.TXDATAL = data;
}

void UART_sendString(char *str)
{
    while (*str)
    {
        UART_sendChar(*str++);
    }
}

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

int I2C_waitWrite(void)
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

int I2C_waitRead(void)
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

void I2C_stop(void)
{
    TWI0.MCTRLB = TWI_MCMD_STOP_gc;
}

// ---------------- IMU ----------------

int IMU_write(unsigned char reg, unsigned char value)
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

int IMU_read(unsigned char reg, unsigned char *value)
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

int IMU_init(void)
{
    unsigned char id;
    char buffer[50];

    imuAddress = 0x6A;

    if (!IMU_read(WHO_AM_I, &id))
    {
        imuAddress = 0x6B;

        if (!IMU_read(WHO_AM_I, &id))
            return 0;
    }

    sprintf(buffer, "WHO_AM_I = 0x%02X\r\n", id);
    UART_sendString(buffer);

    // LSM6DSO expected ID = 0x6C
    if (id != 0x6C)
        return 0;

    // Accelerometer: 104 Hz, +/-2g
    if (!IMU_write(CTRL1_XL, 0x40))
        return 0;

    // Gyroscope: 104 Hz, +/-250 dps
    if (!IMU_write(CTRL2_G, 0x40))
        return 0;

    _delay_ms(100);
    return 1;
}

int IMU_readAxis(unsigned char reg, int *result)
{
    unsigned char low;
    unsigned char high;

    if (!IMU_read(reg, &low))
        return 0;

    if (!IMU_read(reg + 1, &high))
        return 0;

    *result = (int)(short)(((unsigned int)high << 8) | low);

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

    float roll = atan2((float)ay, (float)az)
                 * 180.0 / PI;

    float pitch = atan2(-(float)ax,
                        sqrt((float)ay * ay +
                             (float)az * az))
                  * 180.0 / PI;

    float yawRate = gz * 0.00875;

    *xAngle = (int)roll;
    *yAngle = (int)pitch;
    *zRate = yawRate;

    return 1;
}

// ---------------- MAIN ----------------

int main(void)
{
    char buffer[100];

    int xAngle;
    int yAngle;
    float zRate;

    float yaw = 0.0;

    UART_init();
    _delay_ms(500);

    UART_sendString("UART working\r\n");

    I2C_init();
    UART_sendString("I2C initialized\r\n");

    _delay_ms(200);
    UART_sendString("Checking IMU...\r\n");

    if (!IMU_init())
    {
        UART_sendString("IMU not detected\r\n");

        while (1)
        {
            _delay_ms(1000);
        }
    }

    UART_sendString("IMU connected!\r\n");
    UART_sendString("Reading X, Y, Z angles\r\n");

    while (1)
    {
        if (IMU_getAngles(&xAngle, &yAngle, &zRate))
        {
            // Approximate Z-axis yaw angle
            yaw += zRate * 0.1;

            sprintf(buffer,
                    "X: %d  Y: %d  Z: %d\r\n",
                    xAngle, yAngle, (int)yaw);

            UART_sendString(buffer);
        }
        else
        {
            UART_sendString("IMU read failed\r\n");
        }

        _delay_ms(100);
    }
}
