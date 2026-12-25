#include <new>
#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"

void
Framebuffer::readNativeArea(int x, int y, int w, int h, uint32_t *valuesRef) const {
    for (int row = 0; row < h; row++) {
        for (int column = 0; column < w; column++) {
            *valuesRef++ = nativePixel(x + column, y + row);
        }
    }
}

void
Framebuffer::writeNativeArea(int x, int y, int w, int h, const uint32_t *valuesRef) {
    for (int row = 0; row < h; row++) {
        for (int column = 0; column < w; column++) {
            putNativePixel(x + column, y + row, *valuesRef++);
        }
    }
}

// Scanline fill: for every row the crossings of the edges at the row's center, sorted, are paired into spans. The
// edges themselves are then drawn, so that thin and horizontal parts are not lost.
void
Framebuffer::fillPolygon(const int *xyRef, int count, uint32_t color) {
    if (!xyRef || count < 2) {
        return;
    }
    int top = xyRef[1];
    int bottom = xyRef[1];
    for (int i = 1; i < count; i++) {
        top = xyRef[2 * i + 1] < top ? xyRef[2 * i + 1] : top;
        bottom = xyRef[2 * i + 1] > bottom ? xyRef[2 * i + 1] : bottom;
    }
    /// OWN: deleted in this function.
    int *crossings = count >= 3 ? new (std::nothrow) int[count] : nullptr;
    for (int y = top; crossings && y <= bottom; y++) {
        int found = 0;
        // Twice the row's center, so that the comparisons stay in integers.
        long center = 2L * y + 1;
        for (int i = 0; i < count; i++) {
            int j = (i + 1) % count;
            long y0 = 2L * xyRef[2 * i + 1];
            long y1 = 2L * xyRef[2 * j + 1];
            if ((y0 <= center) == (y1 <= center)) {
                continue;
            }
            long x0 = xyRef[2 * i];
            long x1 = xyRef[2 * j];
            crossings[found++] = (int)(x0 + (x1 - x0) * (center - y0) / (y1 - y0));
        }
        for (int i = 1; i < found; i++) {
            int value = crossings[i];
            int k = i - 1;
            while (k >= 0 && crossings[k] > value) {
                crossings[k + 1] = crossings[k];
                k--;
            }
            crossings[k + 1] = value;
        }
        for (int i = 0; i + 1 < found; i += 2) {
            fillRectangle(crossings[i], y, crossings[i + 1] - crossings[i] + 1, 1, color);
        }
    }
    delete[] crossings;
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        line(xyRef[2 * i], xyRef[2 * i + 1], xyRef[2 * j], xyRef[2 * j + 1], color);
    }
}

void
Framebuffer::putImage(int x, int y, int width, int height, const uint32_t *rgbRef) {
    if (!rgbRef) {
        return;
    }
    for (int row = 0; row < height; row++) {
        for (int column = 0; column < width; column++) {
            pixel(x + column, y + row, rgbRef[(long)row * width + column]);
        }
    }
}

bool
Framebuffer::readImage(int, int, int, int, uint32_t *) const {
    return false;
}
