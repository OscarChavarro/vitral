#ifndef __VSDK_DMX_GUS_PATCH__
#define __VSDK_DMX_GUS_PATCH__

#include "java/lang/String.h"

/**
A line of the table of patches of the Gravis UltraSound of DMX (the DMXGUS lump): an instrument (the General MIDI
programs, then 128 plus the note of each percussion), the instrument whose patch plays it with each amount of
memory of the card (256, 512, 768 and 1024 KB), and the name of its patch
*/
class DmxGusPatch
{
  public:
    /// The amounts of memory of the card
    enum { MEMORY_SIZES = 4 };
    /// The first instrument of the percussion: 128 plus the note
    enum { FIRST_PERCUSSION = 128 };

  private:
    long instrument;
    long patches[MEMORY_SIZES];
    String name;

  public:
    // Only used by ArrayList
    DmxGusPatch();
    DmxGusPatch(long inInstrument, const long inPatches[MEMORY_SIZES], const String &inName);

    long getInstrument() const;
    long getPatch(long memorySize) const;
    const String &getName() const;
};

inline long DmxGusPatch::getInstrument() const
{
    return instrument;
}

/**
The instrument whose patch plays this one with the memory memorySize: 0 for 256 KB to 3 for 1024 KB
*/
inline long DmxGusPatch::getPatch(long memorySize) const
{
    return patches[memorySize];
}

/**
The name of the patch file, without its extension
*/
inline const String &DmxGusPatch::getName() const
{
    return name;
}

#endif
