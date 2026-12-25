#include "vsdk/toolkit/render/dithering/Dithering.h"
#include <stdlib.h>
#include <string.h>
#include "vsdk/toolkit/render/dithering/CutEntry.h"
#include "vsdk/toolkit/render/dithering/CutBox.h"

class Dithering::Finder {
public:
    explicit Finder(const Palette &palette) : count(palette.getCount()), cache(0) {
        for (unsigned i = 0; i < count * 3; i++) {
            int v = palette.getRgb()[i] & 63;
            pal[i] = (v << 2) | (v >> 4);
        }
        cache = (uint16_t *)malloc(CACHE_SIZE * sizeof(uint16_t));
        if (cache) {
            memset(cache, 0xFF, CACHE_SIZE * sizeof(uint16_t));
        }
    }
    ~Finder() {
        if (cache) {
            free(cache);
        }
    }
    Finder(const Finder &) = delete;
    Finder &operator=(const Finder &) = delete;

    int component(unsigned index, unsigned channel) const { return pal[index * 3 + channel]; }

    unsigned nearest(int r, int g, int b) {
        unsigned key = ((unsigned)(r >> 3) << 10) | ((unsigned)(g >> 3) << 5) | (unsigned)(b >> 3);
        if (cache && cache[key] != EMPTY) {
            return cache[key];
        }
        unsigned best = search(r, g, b);
        if (cache) {
            cache[key] = (uint16_t)best;
        }
        return best;
    }

private:
    static constexpr unsigned CACHE_SIZE = 32 * 32 * 32;
    static constexpr uint16_t EMPTY = 0xFFFF;

    unsigned search(int r, int g, int b) const {
        unsigned best = 0;
        int bestDistance = 1 << 30;
        for (unsigned i = 0; i < count; i++) {
            int dr = r - pal[i * 3];
            int dg = g - pal[i * 3 + 1];
            int db = b - pal[i * 3 + 2];
            int distance = dr * dr + dg * dg + db * db;
            if (distance < bestDistance) {
                bestDistance = distance;
                best = i;
            }
        }
        return best;
    }

    unsigned count;
    int pal[MAX_COLORS * 3];
    /// OWN: deleted in `Finder::~Finder`.
    uint16_t *cache;
};

int
Dithering::bayer(unsigned x, unsigned y) {
    unsigned mixed = x ^ y;
    unsigned v = 0;
    for (unsigned bit = 0; bit < 3; bit++) {
        v = (v << 2) | (((y >> bit) & 1) << 1) | ((mixed >> bit) & 1);
    }
    return (int)v;
}

int
Dithering::orderedThreshold(unsigned x, unsigned y) {
    return bayer(x % BAYER_SIZE, y % BAYER_SIZE);
}

void
Dithering::orderedRgb565(uint8_t *rgbRef, unsigned width, unsigned height) {
    if (!rgbRef) {
        return;
    }
    for (unsigned y = 0; y < height; y++) {
        for (unsigned x = 0; x < width; x++) {
            /// BORROW: parameter `rgbRef`; valid in this function; never deleted here.
            uint8_t *pixelRef = rgbRef + ((size_t)y * width + x) * 3;
            unsigned threshold = (unsigned)bayer(x % BAYER_SIZE, y % BAYER_SIZE);
            for (unsigned c = 0; c < 3; c++) {
                unsigned levels = c == 1 ? 63 : 31;
                unsigned scaled = pixelRef[c] * levels;
                unsigned value = scaled / 255;
                if ((scaled % 255) * 64 > threshold * 255 && value < levels) {
                    value++;
                }
                pixelRef[c] = (uint8_t)((value * 255 + levels - 1) / levels);
            }
        }
    }
}

unsigned
Dithering::spreadOf(unsigned colors) {
    unsigned levels = 2;
    while (levels * levels * levels < colors) {
        levels++;
    }
    return 255 / (levels - 1);
}

void
Dithering::convertNearest(Finder &finder, const uint8_t *rgbRef, unsigned width, unsigned height,
                          uint8_t *indicesRef) {
    for (unsigned i = 0; i < width * height; i++) {
        indicesRef[i] = (uint8_t)finder.nearest(rgbRef[i * 3], rgbRef[i * 3 + 1], rgbRef[i * 3 + 2]);
    }
}

void
Dithering::convertOrdered(Finder &finder, const uint8_t *rgbRef, unsigned width, unsigned height,
                          unsigned spread, uint8_t *indicesRef) {
    for (unsigned y = 0; y < height; y++) {
        for (unsigned x = 0; x < width; x++) {
            /// BORROW: parameter `rgbRef`; valid in this function; never deleted here.
            const uint8_t *pRef = rgbRef + (y * width + x) * 3;
            int offset = (bayer(x % BAYER_SIZE, y % BAYER_SIZE) * 2 + 1 - 64) * (int)spread / 128;
            indicesRef[y * width + x] = (uint8_t)finder.nearest(clamp(pRef[0] + offset), clamp(pRef[1] + offset), clamp(pRef[2] + offset));
        }
    }
}

bool
Dithering::convertFloydSteinberg(Finder &finder, const uint8_t *rgbRef, unsigned width, unsigned height,
                                 uint8_t *indicesRef) {
    unsigned cells = (width + 2) * 3;
    /// OWN: deleted in this function.
    int *rows = (int *)malloc(2 * cells * sizeof(int));
    if (!rows) {
        return false;
    }
    memset(rows, 0, 2 * cells * sizeof(int));
    /// BORROW: position inside the buffer `rows`, released with `free` at the end of this function.
    int *currentRef = rows;
    /// BORROW: position inside the buffer `rows`, released with `free` at the end of this function.
    int *nextRef = rows + cells;
    for (unsigned y = 0; y < height; y++) {
        bool leftToRight = (y & 1) == 0;
        int step = leftToRight ? 1 : -1;
        memset(nextRef, 0, cells * sizeof(int));
        for (unsigned i = 0; i < width; i++) {
            unsigned x = leftToRight ? i : width - 1 - i;
            /// BORROW: parameter `rgbRef`; valid in this function; never deleted here.
            const uint8_t *pRef = rgbRef + (y * width + x) * 3;
            /// BORROW: position inside the buffer `rows`, released with `free` at the end of this
            /// function.
            int *hereRef = currentRef + (x + 1) * 3;
            int wanted[3];
            for (unsigned c = 0; c < 3; c++) {
                wanted[c] = clamp(pRef[c] + hereRef[c] / 16);
            }
            unsigned index = finder.nearest(wanted[0], wanted[1], wanted[2]);
            indicesRef[y * width + x] = (uint8_t)index;
            /// BORROW: position inside the buffer `rows`, released with `free` at the end of this
            /// function.
            int *aheadRef = hereRef + step * 3;
            /// BORROW: position inside the buffer `rows`, released with `free` at the end of this
            /// function.
            int *belowRef = nextRef + (x + 1) * 3;
            for (int c = 0; c < 3; c++) {
                int error = wanted[c] - finder.component(index, (unsigned)c);
                aheadRef[c] += error * 7;
                belowRef[c - step * 3] += error * 3;
                belowRef[c] += error * 5;
                belowRef[c + step * 3] += error;
            }
        }
        /// BORROW: position inside the buffer `rows`, released with `free` at the end of this
        /// function.
        int *swapRef = currentRef;
        currentRef = nextRef;
        nextRef = swapRef;
    }
    free(rows);
    return true;
}

bool
Dithering::convert(Method method, const uint8_t *rgbRef, unsigned width, unsigned height, const Palette &palette,
                   uint8_t *indicesRef) {
    if (palette.getCount() == 0 || palette.getCount() > MAX_COLORS) {
        return false;
    }
    Finder finder(palette);
    switch (method) {
    case Method::Nearest:
        convertNearest(finder, rgbRef, width, height, indicesRef);
        return true;
    case Method::Ordered:
        convertOrdered(finder, rgbRef, width, height, spreadOf(palette.getCount()), indicesRef);
        return true;
    case Method::FloydSteinberg:
        return convertFloydSteinberg(finder, rgbRef, width, height, indicesRef);
    }
    return false;
}

static const unsigned CUT_SHIFT[3] = {10, 5, 0};

static unsigned
cutChannel(const CutEntry &e, unsigned channel) { return (e.getKey() >> CUT_SHIFT[channel]) & 31; }

/// BORROW: `entriesRef`, `boxRef`: valid during the call; never deleted here.
static void
measureBox(const CutEntry *entriesRef, CutBox *boxRef) {
    boxRef->setPixels(0);
    for (unsigned c = 0; c < 3; c++) {
        boxRef->getLow()[c] = 31;
        boxRef->getHigh()[c] = 0;
    }
    for (unsigned i = boxRef->getFirst(); i < boxRef->getEnd(); i++) {
        boxRef->setPixels(boxRef->getPixels() + (entriesRef[i].getCount()));
        for (unsigned c = 0; c < 3; c++) {
            unsigned v = cutChannel(entriesRef[i], c);
            if (v < boxRef->getLow()[c]) {
                boxRef->getLow()[c] = v;
            }
            if (v > boxRef->getHigh()[c]) {
                boxRef->getHigh()[c] = v;
            }
        }
    }
    boxRef->setLongest(0);
    for (unsigned c = 1; c < 3; c++) {
        if (boxRef->getHigh()[c] - boxRef->getLow()[c] > boxRef->getHigh()[boxRef->getLongest()] - boxRef->getLow()[boxRef->getLongest()]) {
            boxRef->setLongest(c);
        }
    }
    unsigned side = boxRef->getHigh()[boxRef->getLongest()] - boxRef->getLow()[boxRef->getLongest()];
    uint64_t score = boxRef->getPixels() * side;
    boxRef->setScore(side == 0 ? 0 : (score > 0xFFFFFFFFu ? 0xFFFFFFFFu : (unsigned)score));
}

/// BORROW: `entriesRef`, `boxRef`, `upperRef`: valid during the call; never deleted here.
static void
cutBox(CutEntry *entriesRef, CutBox *boxRef, CutBox *upperRef) {
    unsigned c = boxRef->getLongest();
    uint64_t perValue[32] = {};
    for (unsigned i = boxRef->getFirst(); i < boxRef->getEnd(); i++) {
        perValue[cutChannel(entriesRef[i], c)] += entriesRef[i].getCount();
    }
    unsigned split = boxRef->getLow()[c];
    uint64_t seen = 0;
    while (split < boxRef->getHigh()[c] - 1 && (seen += perValue[split]) * 2 < boxRef->getPixels()) {
        split++;
    }
    unsigned i = boxRef->getFirst();
    unsigned j = boxRef->getEnd();
    while (i < j) {
        if (cutChannel(entriesRef[i], c) <= split) {
            i++;
        } else {
            j--;
            CutEntry tmp = entriesRef[i];
            entriesRef[i] = entriesRef[j];
            entriesRef[j] = tmp;
        }
    }
    upperRef->setFirst(i);
    upperRef->setEnd(boxRef->getEnd());
    boxRef->setEnd(i);
    measureBox(entriesRef, boxRef);
    measureBox(entriesRef, upperRef);
}

bool
Dithering::optimizePalette(const uint8_t *rgbRef, unsigned width, unsigned height, unsigned colors, Palette *outRef) {
    if (colors == 0 || colors > MAX_COLORS) {
        return false;
    }
    const unsigned KEYS = 32 * 32 * 32;
    /// OWN: deleted in this function.
    uint32_t *histogram = (uint32_t *)malloc(KEYS * sizeof(uint32_t));
    /// OWN: deleted in this function.
    CutEntry *entries = (CutEntry *)malloc(KEYS * sizeof(CutEntry));
    if (!histogram || !entries) {
        if (histogram) {
            free(histogram);
        }
        if (entries) {
            free(entries);
        }
        return false;
    }
    memset(histogram, 0, KEYS * sizeof(uint32_t));
    for (unsigned i = 0; i < width * height; i++) {
        histogram[((unsigned)(rgbRef[i * 3] >> 3) << 10) | ((unsigned)(rgbRef[i * 3 + 1] >> 3) << 5) | (unsigned)(rgbRef[i * 3 + 2] >> 3)]++;
    }
    unsigned distinct = 0;
    for (unsigned key = 0; key < KEYS; key++) {
        if (histogram[key]) {
            entries[distinct++] = CutEntry((uint16_t)key, histogram[key]);
        }
    }
    free(histogram);

    CutBox boxes[MAX_COLORS];
    unsigned boxCount = 0;
    if (distinct) {
        boxes[0].setFirst(0);
        boxes[0].setEnd(distinct);
        measureBox(entries, &boxes[0]);
        boxCount = 1;
    }
    while (boxCount && boxCount < colors) {
        unsigned best = 0;
        for (unsigned b = 1; b < boxCount; b++) {
            if (boxes[b].getScore() > boxes[best].getScore()) {
                best = b;
            }
        }
        if (boxes[best].getScore() == 0) {
            break;
        }
        cutBox(entries, &boxes[best], &boxes[boxCount]);
        boxCount++;
    }

    outRef->setCount(colors);
    for (unsigned b = 0; b < colors; b++) {
        int rgb6[3] = {0, 0, 0};
        if (b < boxCount) {
            uint64_t sum[3] = {0, 0, 0};
            for (unsigned i = boxes[b].getFirst(); i < boxes[b].getEnd(); i++) {
                for (unsigned c = 0; c < 3; c++) {
                    unsigned v5 = cutChannel(entries[i], c);
                    sum[c] += (uint64_t)((v5 << 3) | (v5 >> 2)) * entries[i].getCount();
                }
            }
            for (unsigned c = 0; c < 3; c++) {
                rgb6[c] = (int)((sum[c] / boxes[b].getPixels()) >> 2);
            }
        } else if (boxCount) {
            for (unsigned c = 0; c < 3; c++) {
                rgb6[c] = outRef->getRgb()[c];
            }
        }
        for (unsigned c = 0; c < 3; c++) {
            outRef->getRgb()[b * 3 + c] = rgb6[c];
        }
    }
    free(entries);
    return true;
}
