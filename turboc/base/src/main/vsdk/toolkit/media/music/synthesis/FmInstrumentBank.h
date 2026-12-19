#ifndef __VSDK_FM_INSTRUMENT_BANK__
#define __VSDK_FM_INSTRUMENT_BANK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"

/**
The instruments of an `FmSynthesizer`: one for each program, and one for each
key of the percussion from a first one on

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmInstrumentBank`.
*/
class FmInstrumentBank
{
  private:
    ArrayList<FmInstrument> programs;
    ArrayList<FmInstrument> percussions;
    int firstPercussionKey;

  public:
    FmInstrumentBank(const ArrayList<FmInstrument> &inPrograms, const ArrayList<FmInstrument> &inPercussions,
                     int inFirstPercussionKey);

    long getProgramCount() const;

    const FmInstrument &getProgram(int program) const;

    /**
    The instruments of the programs and of the percussion
    */
    long getInstrumentCount() const;

    /**
    The programs come first, and then the percussion
    */
    const FmInstrument &getInstrument(int index) const;

    long getPercussionCount() const;

    BOOLEAN hasPercussion(int key) const;

    int getFirstPercussionKey() const;

    const FmInstrument &getPercussion(int key) const;
};

inline int FmInstrumentBank::getFirstPercussionKey() const
{
    return firstPercussionKey;
}

#endif
