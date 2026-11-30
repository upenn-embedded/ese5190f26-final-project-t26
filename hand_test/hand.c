#include <stdint.h>
#include "hand.h"
#include "LCD_GFX.h"

// All coordinates below are relative to the top-left corner of the drawing
// (0..HAND_WIDTH-1, 0..HAND_HEIGHT-1). Shapes are filled with horizontal
// spans drawn by LCD_drawBlock, which is much faster than single pixels.

static uint8_t ox, oy;   // screen position of the drawing

// One horizontal line from x0 to x1 at row y.
static void span(uint8_t x0, uint8_t x1, uint8_t y, uint16_t color)
{
    LCD_drawBlock(ox + x0, oy + y, ox + x1, oy + y, color);
}

static void fillRect(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,
                     uint16_t color)
{
    LCD_drawBlock(ox + x0, oy + y0, ox + x1, oy + y1, color);
}

static void fillCircle(uint8_t cx, uint8_t cy, uint8_t r, uint16_t color)
{
    int16_t dx = r;

    for (int16_t dy = -(int16_t)r; dy <= (int16_t)r; dy++)
    {
        // Widest dx that is still inside the circle on this row.
        while (dx > 0 && dx * dx + dy * dy > (int16_t)r * r)
            dx--;

        // dx shrinks going down past the middle; grow it back on the way up.
        while ((dx + 1) * (dx + 1) + dy * dy <= (int16_t)r * r)
            dx++;

        span(cx - dx, cx + dx, cy + dy, color);
    }
}

// ---------------- HAND GEOMETRY ----------------

// Fingers (index, middle, ring, pinky) from left to right.
#define FINGER_W      9
#define FINGER_R      4      // fingertip radius
#define FINGER_BOTTOM 44     // where fingers join the palm
#define TIP_LEN       9      // height of the highlighted fingertip zone

static const uint8_t finger_x[4]   = { 24, 38, 52, 66 };   // 5 px gaps
static const uint8_t finger_top[4] = {  6,  0,  4, 14 };
static const uint8_t finger_flag[4] = {
    HAND_INDEX, HAND_MIDDLE, HAND_RING, HAND_PINKY
};

// Thumb: thick diagonal from the tip down to the palm.
#define THUMB_TIP_X   7
#define THUMB_TIP_Y   48
#define THUMB_BASE_X  31
#define THUMB_BASE_Y  82
#define THUMB_HALF_W  7
#define THUMB_TIP_R   7

// Palm
#define PALM_X0       24
#define PALM_X1       74
#define PALM_Y0       42
#define PALM_Y1       84     // straight part; corners are rounded below this
#define PALM_CORNER_R 8
#define PALM_SENSOR_X 49
#define PALM_SENSOR_Y 67
#define PALM_SENSOR_R 12

// Wrist
#define WRIST_X0      31
#define WRIST_X1      67

static void drawFinger(uint8_t i, uint16_t tipColor)
{
    uint8_t x = finger_x[i];
    uint8_t top = finger_top[i];
    uint8_t cx = x + FINGER_R;

    // Finger body
    fillRect(x, top + FINGER_R, x + FINGER_W - 1, FINGER_BOTTOM, HAND_SKIN);

    // Fingertip: rounded cap plus the top part of the finger
    fillCircle(cx, top + FINGER_R, FINGER_R, tipColor);
    fillRect(x, top + FINGER_R, x + FINGER_W - 1, top + TIP_LEN - 1, tipColor);
}

static void drawThumb(uint16_t tipColor)
{
    // Body: one span per row, centred on the line from tip to base.
    for (uint8_t y = THUMB_TIP_Y; y <= THUMB_BASE_Y; y++)
    {
        uint8_t xc = THUMB_TIP_X +
            (uint16_t)(y - THUMB_TIP_Y) * (THUMB_BASE_X - THUMB_TIP_X) /
            (THUMB_BASE_Y - THUMB_TIP_Y);

        span(xc - THUMB_HALF_W, xc + THUMB_HALF_W, y, HAND_SKIN);
    }

    // Rounded tip
    fillCircle(THUMB_TIP_X, THUMB_TIP_Y, THUMB_TIP_R, tipColor);
}

static void drawPalm(uint16_t sensorColor)
{
    // Straight part
    fillRect(PALM_X0, PALM_Y0, PALM_X1, PALM_Y1, HAND_SKIN);

    // Rounded bottom corners
    fillCircle(PALM_X0 + PALM_CORNER_R, PALM_Y1, PALM_CORNER_R, HAND_SKIN);
    fillCircle(PALM_X1 - PALM_CORNER_R, PALM_Y1, PALM_CORNER_R, HAND_SKIN);
    fillRect(PALM_X0 + PALM_CORNER_R, PALM_Y1,
             PALM_X1 - PALM_CORNER_R, PALM_Y1 + PALM_CORNER_R, HAND_SKIN);

    // Palm sensor area (only drawn when highlighted)
    if (sensorColor != HAND_SKIN)
        fillCircle(PALM_SENSOR_X, PALM_SENSOR_Y, PALM_SENSOR_R, sensorColor);
}

void Hand_draw(uint8_t x, uint8_t y, uint8_t contacts)
{
    ox = x;
    oy = y;

    // Thumb first so the palm covers its base.
    drawThumb((contacts & HAND_THUMB) ? HAND_CONTACT : HAND_SKIN);

    drawPalm((contacts & HAND_PALM) ? HAND_CONTACT : HAND_SKIN);

    for (uint8_t i = 0; i < 4; i++)
    {
        drawFinger(i, (contacts & finger_flag[i]) ? HAND_CONTACT : HAND_SKIN);
    }

    // Wrist
    fillRect(WRIST_X0, PALM_Y1 + PALM_CORNER_R,
             WRIST_X1, HAND_HEIGHT - 1, HAND_SKIN);
}
