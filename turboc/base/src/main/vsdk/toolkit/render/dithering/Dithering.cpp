#include <stdlib.h>
#include <string.h>
#include "vsdk/toolkit/render/dithering/Dithering.h"

class DitheringFinder {
private:
    unsigned count;
    int pal[256 * 3];
    /// OWN: blocks of `malloc`, made on first use; released with `free` in
    /// `DitheringFinder::~DitheringFinder`.
    unsigned short *cache[32];

public:
    DitheringFinder(const Dithering::Palette &palette) : count(palette.getCount()) {
        unsigned i;
        for (i = 0; i < count * 3; i++) {
            int v = palette.getRgb()[i] & 63;
            pal[i] = (v << 2) | (v >> 4);
        }
        for (i = 0; i < 32; i++) cache[i] = 0;
    }
    ~DitheringFinder() {
        unsigned i;
        for (i = 0; i < 32; i++) free(cache[i]);
    }
    int component(unsigned index, unsigned channel) const { return pal[index * 3 + channel]; }
    unsigned nearest(int r, int g, int b) {
        unsigned key = ((unsigned)(r >> 3) << 10) | ((unsigned)(g >> 3) << 5) | (unsigned)(b >> 3);
        unsigned block = key >> 10, offset = key & 1023, best = 0, i;
        if (!cache[block]) {
            cache[block] = (unsigned short *)malloc(1024U * sizeof(unsigned short));
            if (cache[block]) memset(cache[block], 255, 1024U * sizeof(unsigned short));
        }
        if (cache[block] && cache[block][offset] != 0xffffU) return cache[block][offset];
        long distance = 2147483647L;
        for (i = 0; i < count; i++) {
            long dr = r - pal[i * 3], dg = g - pal[i * 3 + 1], db = b - pal[i * 3 + 2];
            long d = dr * dr + dg * dg + db * db;
            if (d < distance) { distance = d; best = i; }
        }
        if (cache[block]) cache[block][offset] = (unsigned short)best;
        return best;
    }
private:
    DitheringFinder(const DitheringFinder &);
    DitheringFinder &operator=(const DitheringFinder &);
};

static int ditheringBayer(unsigned x, unsigned y) {
    unsigned mixed = x ^ y, v = 0, bit;
    for (bit = 0; bit < 3; bit++) v = (v << 2) | (((y >> bit) & 1) << 1) | ((mixed >> bit) & 1);
    return (int)v;
}
int Dithering::orderedThreshold(unsigned x, unsigned y) { return ditheringBayer(x % 8, y % 8); }
static int ditheringClamp(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

void Dithering::orderedRgb565(unsigned char DITHERING_HUGE *rgbRef, unsigned width, unsigned height) {
    unsigned x, y, c;
    if (!rgbRef) return;
    for (y = 0; y < height; y++) for (x = 0; x < width; x++) {
        unsigned long p = ((unsigned long)y * width + x) * 3UL;
        unsigned threshold = (unsigned)ditheringBayer(x % 8, y % 8);
        for (c = 0; c < 3; c++) {
            unsigned levels = c == 1 ? 63 : 31, scaled = (unsigned)rgbRef[p + c] * levels;
            unsigned value = scaled / 255;
            if ((unsigned long)(scaled % 255) * 64UL > (unsigned long)threshold * 255UL && value < levels) value++;
            rgbRef[p + c] = (unsigned char)((value * 255U + levels - 1) / levels);
        }
    }
}

BOOLEAN Dithering::convert(Method method, const unsigned char DITHERING_HUGE *rgbRef, unsigned width, unsigned height,
                            const Palette &palette, unsigned char DITHERING_HUGE *indicesRef) {
    unsigned x, y, c, levels, spread;
    if (!rgbRef || !indicesRef || !palette.getCount() || palette.getCount() > MAX_COLORS ||
        (method != Nearest && method != Ordered && method != FloydSteinberg)) return FALSE;
    DitheringFinder finder(palette);
    levels = 2;
    while ((unsigned long)levels * levels * levels < palette.getCount()) levels++;
    spread = 255 / (levels - 1);
    if (method != FloydSteinberg) {
        for (y = 0; y < height; y++) for (x = 0; x < width; x++) {
            unsigned long i = (unsigned long)y * width + x, p = i * 3UL;
            int offset = method == Ordered ? (ditheringBayer(x % 8, y % 8) * 2 + 1 - 64) * (int)spread / 128 : 0;
            indicesRef[i] = (unsigned char)finder.nearest(ditheringClamp(rgbRef[p] + offset), ditheringClamp(rgbRef[p + 1] + offset),
                                                       ditheringClamp(rgbRef[p + 2] + offset));
        }
        return TRUE;
    }
    /* Two separate rows keep each allocation within a real-mode segment. */
    if ((unsigned long)(width + 2UL) * 3UL * sizeof(int) > 65520UL) return FALSE;
    unsigned cells = (width + 2U) * 3U;
    /// OWN: deleted in this function.
    int *current = (int *)calloc(cells, sizeof(int));
    /// OWN: deleted in this function.
    int *next = (int *)calloc(cells, sizeof(int));
    if (!current || !next) { free(current); free(next); return FALSE; }
    /// OWN: `first`, `second`: deleted in this function.
    int *first = current, *second = next;
    for (y = 0; y < height; y++) {
        int step = (y & 1) ? -1 : 1;
        memset(next, 0, cells * sizeof(int));
        for (unsigned i = 0; i < width; i++) {
            x = step == 1 ? i : width - 1 - i;
            unsigned long pos = (unsigned long)y * width + x, p = pos * 3UL;
            unsigned here = (x + 1) * 3;
            int wanted[3];
            for (c = 0; c < 3; c++) wanted[c] = ditheringClamp(rgbRef[p + c] + current[here + c] / 16);
            unsigned index = finder.nearest(wanted[0], wanted[1], wanted[2]);
            indicesRef[pos] = (unsigned char)index;
            for (c = 0; c < 3; c++) {
                int error = wanted[c] - finder.component(index, c);
                current[(int)here + step * 3 + c] += error * 7;
                next[(int)here - step * 3 + c] += error * 3;
                next[here + c] += error * 5;
                next[(int)here + step * 3 + c] += error;
            }
        }
        /// OWN: deleted in this function.
        int *swap = current; current = next; next = swap;
    }
    free(first); free(second);
    return TRUE;
}

class DitheringEntry {
private:
    unsigned short key;
    unsigned long count;

public:
    void set(unsigned short inKey, unsigned long inCount) { key = inKey; count = inCount; }
    unsigned short getKey() const { return key; }
    unsigned long getCount() const { return count; }
};
class DitheringBox {
private:
    unsigned first, end, low[3], high[3], longest;
    double pixels, score;

public:
    unsigned getFirst() const { return first; }
    void setFirst(unsigned value) { first = value; }
    unsigned getEnd() const { return end; }
    void setEnd(unsigned value) { end = value; }
    /// BORROW (return): array `low`; never deleted by the caller.
    unsigned *getLow() { return low; }
    /// BORROW (return): array `high`; never deleted by the caller.
    unsigned *getHigh() { return high; }
    unsigned getLongest() const { return longest; }
    void setLongest(unsigned value) { longest = value; }
    double getPixels() const { return pixels; }
    void setPixels(double value) { pixels = value; }
    double getScore() const { return score; }
    void setScore(double value) { score = value; }
};
static unsigned ditheringChannel(const DitheringEntry &e, unsigned c) { return (e.getKey() >> (10 - c * 5)) & 31; }
/// BORROW: `blocksRef`: valid during the call; never deleted here.
static DitheringEntry &ditheringEntry(DitheringEntry **blocksRef, unsigned i) { return blocksRef[i >> 10][i & 1023]; }
/// BORROW: `entriesRef`: valid during the call; never deleted here.
static void ditheringMeasure(DitheringEntry **entriesRef, DitheringBox &box) {
    unsigned i, c;
    box.setPixels(0);
    for (c = 0; c < 3; c++) { box.getLow()[c] = 31; box.getHigh()[c] = 0; }
    for (i = box.getFirst(); i < box.getEnd(); i++) {
        DitheringEntry &e = ditheringEntry(entriesRef, i); box.setPixels(box.getPixels() + e.getCount());
        for (c = 0; c < 3; c++) {
            unsigned v = ditheringChannel(e, c);
            if (v < box.getLow()[c]) box.getLow()[c] = v;
            if (v > box.getHigh()[c]) box.getHigh()[c] = v;
        }
    }
    box.setLongest(0);
    for (c = 1; c < 3; c++) if (box.getHigh()[c] - box.getLow()[c] > box.getHigh()[box.getLongest()] - box.getLow()[box.getLongest()]) box.setLongest(c);
    box.setScore(box.getPixels() * (box.getHigh()[box.getLongest()] - box.getLow()[box.getLongest()]));
    if (box.getScore() > 4294967295.0) box.setScore(4294967295.0);
}

BOOLEAN Dithering::optimizePalette(const unsigned char DITHERING_HUGE *rgbRef, unsigned width, unsigned height,
                                    unsigned colors, Palette *outRef) {
    if (!rgbRef || !outRef || !colors || colors > MAX_COLORS) return FALSE;
    /// OWN: blocks of `calloc`, made on first use; released with `free` in this function.
    unsigned long *hist[32];
    /// OWN: blocks of `malloc`, made on first use; released with `free` in this function.
    DitheringEntry *entries[32];
    unsigned b, c, distinct = 0, boxCount = 0;
    for (b = 0; b < 32; b++) { hist[b] = 0; entries[b] = 0; }
    BOOLEAN ok = TRUE;
    unsigned long pixels = (unsigned long)width * height, p;
    for (p = 0; p < pixels; p++) {
        unsigned long pos = p * 3UL;
        unsigned key = ((unsigned)(rgbRef[pos] >> 3) << 10) | ((unsigned)(rgbRef[pos + 1] >> 3) << 5) | (rgbRef[pos + 2] >> 3);
        unsigned block = key >> 10;
        if (!hist[block]) hist[block] = (unsigned long *)calloc(1024U, sizeof(unsigned long));
        if (!hist[block]) { ok = FALSE; break; }
        hist[block][key & 1023]++;
    }
    for (b = 0; b < 32 && ok; b++) if (hist[b]) {
        for (unsigned k = 0; k < 1024; k++) if (hist[b][k]) {
            unsigned block = distinct >> 10;
            if (!entries[block]) entries[block] = (DitheringEntry *)malloc(1024U * sizeof(DitheringEntry));
            if (!entries[block]) { ok = FALSE; break; }
            DitheringEntry &e = ditheringEntry(entries, distinct++);
            e.set((unsigned short)(b * 1024U + k), hist[b][k]);
        }
    }
    for (b = 0; b < 32; b++) free(hist[b]);
    /// OWN: deleted in this function.
    DitheringBox *boxes = ok ? (DitheringBox *)malloc(MAX_COLORS * sizeof(DitheringBox)) : 0;
    if (!boxes) ok = FALSE;
    if (ok && distinct) { boxes[0].setFirst(0); boxes[0].setEnd(distinct); ditheringMeasure(entries, boxes[0]); boxCount = 1; }
    while (ok && boxCount && boxCount < colors) {
        unsigned best = 0;
        for (b = 1; b < boxCount; b++) if (boxes[b].getScore() > boxes[best].getScore()) best = b;
        DitheringBox &box = boxes[best];
        if (box.getScore() == 0) break;
        c = box.getLongest();
        double perValue[32]; memset(perValue, 0, sizeof(perValue));
        unsigned i;
        for (i = box.getFirst(); i < box.getEnd(); i++) perValue[ditheringChannel(ditheringEntry(entries, i), c)] += ditheringEntry(entries, i).getCount();
        unsigned split = box.getLow()[c]; double seen = 0;
        while (split < box.getHigh()[c] - 1 && (seen += perValue[split]) * 2 < box.getPixels()) split++;
        i = box.getFirst(); unsigned j = box.getEnd();
        while (i < j) {
            if (ditheringChannel(ditheringEntry(entries, i), c) <= split) i++;
            else { j--; DitheringEntry tmp = ditheringEntry(entries, i); ditheringEntry(entries, i) = ditheringEntry(entries, j); ditheringEntry(entries, j) = tmp; }
        }
        DitheringBox &upper = boxes[boxCount++]; upper.setFirst(i); upper.setEnd(box.getEnd()); box.setEnd(i);
        ditheringMeasure(entries, box); ditheringMeasure(entries, upper);
    }
    if (ok) {
        outRef->setCount(colors);
        for (b = 0; b < colors; b++) {
            double sum[3] = {0, 0, 0};
            if (b < boxCount) {
                DitheringBox &box = boxes[b];
                for (unsigned i = box.getFirst(); i < box.getEnd(); i++) for (c = 0; c < 3; c++) {
                    DitheringEntry &e = ditheringEntry(entries, i);
                    unsigned v = ditheringChannel(e, c); sum[c] += (double)((v << 3) | (v >> 2)) * e.getCount();
                }
                for (c = 0; c < 3; c++) outRef->getRgb()[b * 3 + c] = (int)(sum[c] / box.getPixels()) >> 2;
            } else for (c = 0; c < 3; c++) outRef->getRgb()[b * 3 + c] = boxCount ? outRef->getRgb()[c] : 0;
        }
    }
    free(boxes);
    for (b = 0; b < 32; b++) free(entries[b]);
    return ok;
}
