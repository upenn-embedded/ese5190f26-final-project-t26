
#ifndef PALM_H
#define PALM_H

// Initialize palm pressure sensor
void Palm_init(void);

// Read palm pressure sensor
unsigned int Palm_read(void);

// Detect palm contact
int Palm_pressed(void);

#endif
