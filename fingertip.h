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

#ifndef FINGERTIP_H
#define FINGERTIP_H

#include <stdint.h>

void FSR_init(void);
uint16_t FSR_read(void);

#endif
*/



#ifndef FINGERTIP_H
#define FINGERTIP_H

#include <stdint.h>

void Fingertip_init(void);

uint16_t Fingertip_read(uint8_t finger);

void Fingertip_update(void);

uint16_t Fingertip_getValue(uint8_t finger);

uint8_t Fingertip_isContact(uint8_t finger);

// Active-session readings for the two connected FSRs.
void Fingertip_updateActive(void);
void Fingertip_resetContacts(void);
uint8_t Fingertip_isReleased(uint8_t finger);

#endif
