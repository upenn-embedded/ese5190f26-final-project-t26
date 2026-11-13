
#ifndef IMU_H
#define IMU_H

#include <stdint.h>

// Initialize the IMU and I2C communication
uint8_t IMU_init(void);

// Read and update the current X, Y, Z angles
uint8_t IMU_update(void);

// Get the most recent orientation angles
float IMU_getX(void);
float IMU_getY(void);
float IMU_getZ(void);

// Save the current hand orientation
void IMU_setReference(void);

// Get the starting orientation
float IMU_getStartX(void);
float IMU_getStartY(void);
float IMU_getStartZ(void);

// Get movement relative to starting orientation
float IMU_getChangeX(void);
float IMU_getChangeY(void);
float IMU_getChangeZ(void);

#endif
