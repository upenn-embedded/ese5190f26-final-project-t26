
#ifndef IMU_H_
#define IMU_H_

void I2C_init(void);

int IMU_init(void);

int IMU_getAngles(int *xAngle, int *yAngle, float *zRate);

// Returns:
//  1 = one gyroscope sample was read
//  0 = FIFO is empty
//  2 = a non-gyroscope FIFO record was skipped
// -1 = I2C read error
int IMU_readGyroFIFO(int *gzRaw);

// Collects 104 stationary samples to calculate Z-axis bias.
// Keep the sensor completely still during calibration.
int IMU_calibrateGyroZ(float *biasRaw);

#endif
