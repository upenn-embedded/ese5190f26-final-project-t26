//Test 1
// 0x01BE
// 0x0234
// 0x0271
// 0x0275
// 0x0289
// 0x028D
// Test 2
// 0x0000
// 0x0196
// 0x0266
// 0x027F
// 0x028C

/*
// 1 fingertip sensor test code

#ifndef FSR_H
#define FSR_H

#include <stdint.h>

void FSR_init(void);
uint16_t FSR_read(void);

#endif
*/


#ifndef FINGER_SENSORS_H
#define FINGER_SENSORS_H

#include <stdint.h>

void FingerSensors_init(void);

uint16_t FingerSensors_read(uint8_t finger);

void FingerSensors_update(void);

uint16_t FingerSensors_getValue(uint8_t finger);

uint8_t FingerSensors_isContact(uint8_t finger);

#endif
