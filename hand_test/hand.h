#ifndef HAND_H
#define HAND_H

#include <stdint.h>


#define HAND_INDEX   0x01
#define HAND_MIDDLE  0x02
#define HAND_RING    0x04
#define HAND_PINKY   0x08
#define HAND_THUMB   0x10
#define HAND_PALM    0x20
#define HAND_NONE    0x00

// Size of the drawing in pixels
#define HAND_WIDTH   75
#define HAND_HEIGHT  110

#define HAND_SKIN     0xD550   // tan
#define HAND_CONTACT  0x07E0   // green

// Draw a right hand 
void Hand_draw(uint8_t x, uint8_t y, uint8_t contacts);

#endif
