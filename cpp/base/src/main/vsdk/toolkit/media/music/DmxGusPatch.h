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
    static constexpr int MEMORY_SIZES = 4;
    /// The first instrument of the percussion: 128 plus the note
    static constexpr int FIRST_PERCUSSION = 128;

  private:
    int instrument;
    int patches[MEMORY_SIZES];
    java::String name;

  public:
    // Only used by ArrayList
    DmxGusPatch();
    DmxGusPatch(int inInstrument, const int inPatches[MEMORY_SIZES], const java::String &inName);

    int getInstrument() const;
    int getPatch(int memorySize) const;
    const java::String &getName() const;
};

/**
The instrument 0 played by itself without a name, for the lists
*/
inline DmxGusPatch::DmxGusPatch()
    : instrument(0), patches(), name()
{
}

inline DmxGusPatch::DmxGusPatch(int inInstrument, const int inPatches[MEMORY_SIZES], const java::String &inName)
    : instrument(inInstrument), patches(), name(inName)
{
    for (int i = 0; i < MEMORY_SIZES; i++)
    {
        patches[i] = inPatches[i];
    }
}

inline int DmxGusPatch::getInstrument() const
{
    return instrument;
}

/**
The instrument whose patch plays this one with the memory memorySize: 0 for 256 KB to 3 for 1024 KB
*/
inline int DmxGusPatch::getPatch(int memorySize) const
{
    return patches[memorySize];
}

/**
The name of the patch file, without its extension
*/
inline const java::String &DmxGusPatch::getName() const
{
    return name;
}

#endif
