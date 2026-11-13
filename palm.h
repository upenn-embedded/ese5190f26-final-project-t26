
#ifndef PALM_H
#define PALM_H

#include <stdint.h>

// Initialize palm pressure sensor
void Palm_init(void);

// Read raw palm pressure value (0-4095)
uint16_t Palm_read(void);

// Update the stored palm pressure reading
void Palm_update(void);

// Get the most recent palm pressure reading
uint16_t Palm_getValue(void);

// Return 1 if palm contact is detected, 0 otherwise
uint8_t Palm_isContact(void);

#endif
