#ifndef __VSDK_MUS_HEADER__
#define __VSDK_MUS_HEADER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

/**
The header of a music lump of the Doom engine (MUS): where its score is in
the lump, how many channels it uses, and the instruments that it plays, so
that a program loads only those. An instrument is a program of General MIDI,
from 0 to 127, or 100 plus the key of a percussion one (135 to 181).

C++ port of Java's `vsdk.toolkit.io.music.doom.MusHeader`.
*/
class MusHeader
{
  public:
    /// What is added to the key of a percussion instrument
    enum { PERCUSSION_OFFSET = 100 };
    enum { FIRST_PERCUSSION_INSTRUMENT = 128 };

  private:
    long scoreLength;
    long scoreStart;
    long primaryChannels;
    long secondaryChannels;
    ArrayList<int> instruments;

  public:
    MusHeader(long inScoreLength, long inScoreStart, long inPrimaryChannels, long inSecondaryChannels,
              const ArrayList<int> &inInstruments);

    /**
    The bytes of the score
    */
    long getScoreLength() const;

    /**
    The byte of the lump where the score starts
    */
    long getScoreStart() const;

    /**
    The channels used from 0 on, without the percussion one
    */
    long getPrimaryChannels() const;

    /**
    The channels used from 10 on
    */
    long getSecondaryChannels() const;

    long getInstrumentCount() const;

    int getInstrument(long index) const;
};

inline long MusHeader::getScoreLength() const
{
    return scoreLength;
}

inline long MusHeader::getScoreStart() const
{
    return scoreStart;
}

inline long MusHeader::getPrimaryChannels() const
{
    return primaryChannels;
}

inline long MusHeader::getSecondaryChannels() const
{
    return secondaryChannels;
}

#endif
