#ifndef __CUT_BOX__
#define __CUT_BOX__
#include <stdint.h>

class CutBox {
private:
    unsigned first;
    unsigned end;
    uint64_t pixels;
    unsigned low[3];
    unsigned high[3];
    unsigned longest;
    unsigned score;

public:
    unsigned int getFirst() const { return first; }
    void setFirst(unsigned int value) { first = value; }
    unsigned int getEnd() const { return end; }
    void setEnd(unsigned int value) { end = value; }
    uint64_t getPixels() const { return pixels; }
    void setPixels(uint64_t value) { pixels = value; }
    /// BORROW (return): array `low`; never deleted by the caller.
    const unsigned int *getLow() const { return low; }
    /// BORROW (return): array `low`; never deleted by the caller.
    unsigned int *getLow() { return low; }
    /// BORROW (return): array `high`; never deleted by the caller.
    const unsigned int *getHigh() const { return high; }
    /// BORROW (return): array `high`; never deleted by the caller.
    unsigned int *getHigh() { return high; }
    unsigned int getLongest() const { return longest; }
    void setLongest(unsigned int value) { longest = value; }
    unsigned int getScore() const { return score; }
    void setScore(unsigned int value) { score = value; }
};

#endif
