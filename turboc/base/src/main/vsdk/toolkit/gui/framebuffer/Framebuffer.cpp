#include <stddef.h>
#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"

// Scanline fill: for every row the crossings of the edges at the row's center, sorted, are paired into spans. The
// edges themselves are then drawn, so that thin and horizontal parts are not lost.
void
Framebuffer::fillPolygon(const int *xyRef, int count, unsigned long color)
{
    if ( !xyRef || count < 2 ) {
        return;
    }
    int top = xyRef[1];
    int bottom = xyRef[1];
    int i;
    for ( i = 1; i < count; i++ ) {
        top = xyRef[2 * i + 1] < top ? xyRef[2 * i + 1] : top;
        bottom = xyRef[2 * i + 1] > bottom ? xyRef[2 * i + 1] : bottom;
    }
    /// OWN: deleted in this function.
    int *crossings = count >= 3 ? new int[count] : (int *)NULL;
    int y;
    for ( y = top; crossings && y <= bottom; y++ ) {
        int found = 0;
        // Twice the row's center, so that the comparisons stay in integers.
        long center = 2L * y + 1;
        for ( i = 0; i < count; i++ ) {
            int j = (i + 1) % count;
            long y0 = 2L * xyRef[2 * i + 1];
            long y1 = 2L * xyRef[2 * j + 1];
            if ( (y0 <= center) == (y1 <= center) ) {
                continue;
            }
            long x0 = xyRef[2 * i];
            long x1 = xyRef[2 * j];
            crossings[found++] = (int)(x0 + (x1 - x0) * (center - y0) / (y1 - y0));
        }
        for ( i = 1; i < found; i++ ) {
            int value = crossings[i];
            int k = i - 1;
            while ( k >= 0 && crossings[k] > value ) {
                crossings[k + 1] = crossings[k];
                k--;
            }
            crossings[k + 1] = value;
        }
        for ( i = 0; i + 1 < found; i += 2 ) {
            fillRectangle(crossings[i], y, crossings[i + 1] - crossings[i] + 1, 1, color);
        }
    }
    delete[] crossings;
    for ( i = 0; i < count; i++ ) {
        int j = (i + 1) % count;
        line(xyRef[2 * i], xyRef[2 * i + 1], xyRef[2 * j], xyRef[2 * j + 1], color);
    }
}

void
Framebuffer::putImage(int x, int y, int width, int height, const unsigned long *rgbRef)
{
    if ( !rgbRef ) {
        return;
    }
    int row;
    for ( row = 0; row < height; row++ ) {
        int column;
        for ( column = 0; column < width; column++ ) {
            pixel(x + column, y + row, rgbRef[(long)row * width + column]);
        }
    }
}

BOOLEAN
Framebuffer::readImage(int, int, int, int, unsigned long *) const
{
    return FALSE;
}
