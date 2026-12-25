#ifndef __CUT_ENTRY__
#define __CUT_ENTRY__
#include <stdint.h>

class CutEntry {
private:
    uint16_t key;
    uint32_t count;

public:
    CutEntry(uint16_t key, uint32_t count) : key(key), count(count) {}

    uint16_t getKey() const { return key; }
    uint32_t getCount() const { return count; }
};

#endif
