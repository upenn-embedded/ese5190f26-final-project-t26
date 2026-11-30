#ifndef HAND_H
#define HAND_H

#include <stdint.h>

// Contact flags for Hand_draw(). OR them together to highlight several zones,
// e.g. Hand_draw(x, y, HAND_INDEX | HAND_THUMB | HAND_PALM);
#define HAND_INDEX   0x01
#define HAND_MIDDLE  0x02
#define HAND_RING    0x04
#define HAND_PINKY   0x08
#define HAND_THUMB   0x10
#define HAND_PALM    0x20
#define HAND_NONE    0x00

// Size of the drawing in pixels (its bounding box).
#define HAND_WIDTH   75
#define HAND_HEIGHT  110

// Colors (RGB565)
#define HAND_SKIN     0xD550   // tan
#define HAND_CONTACT  0x07E0   // green

// Draw a right hand (palm facing the viewer, thumb on the left) with its
// top-left corner at (x, y). Zones whose flag is set in `contacts` are
// drawn green: fingertips, thumb tip, and the palm sensor area.
void Hand_draw(uint8_t x, uint8_t y, uint8_t contacts);

#endif
