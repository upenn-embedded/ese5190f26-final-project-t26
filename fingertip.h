#ifndef FINGERTIP_H
#define FINGERTIP_H

#include <stdint.h>

void Fingertip_init(void);

uint16_t Fingertip_read(uint8_t finger);

void Fingertip_update(void);

uint16_t Fingertip_getValue(uint8_t finger);

uint8_t Fingertip_isContact(uint8_t finger);

// Active-session readings for the five connected FSRs.
void Fingertip_updateActive(void);
void Fingertip_resetContacts(void);
uint8_t Fingertip_isReleased(uint8_t finger);

#endif
