#ifndef __VSDK_DMX_INSTRUMENT_BANK__
#define __VSDK_DMX_INSTRUMENT_BANK__

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/music/DmxInstrument.h"

/**
The instruments of the OPL music of DMX (the GENMIDI lump): the 128 of the General MIDI programs, then the 47
percussion instruments of the notes 35 to 81 of the MIDI channel 10
*/
class DmxInstrumentBank
{
  public:
    static constexpr int PROGRAMS = 128;
    static constexpr int PERCUSSIONS = 47;
    /// The note of the first percussion instrument
    static constexpr int FIRST_PERCUSSION_NOTE = 35;

  private:
    java::ArrayList<DmxInstrument> instruments;

  public:
    /**
    instruments has the PROGRAMS instruments, then the PERCUSSIONS ones
    */
    explicit DmxInstrumentBank(const java::ArrayList<DmxInstrument> &inInstruments);

    int getCount() const;
    const DmxInstrument &getInstrument(int index) const;
    const DmxInstrument &getProgram(int program) const;
    bool hasPercussion(int note) const;
    const DmxInstrument &getPercussion(int note) const;
};

inline DmxInstrumentBank::DmxInstrumentBank(const java::ArrayList<DmxInstrument> &inInstruments)
    : instruments(inInstruments)
{
}

inline int DmxInstrumentBank::getCount() const
{
    return static_cast<int>(instruments.size());
}

inline const DmxInstrument &DmxInstrumentBank::getInstrument(int index) const
{
    return instruments.get(index);
}

/**
The instrument of a General MIDI program, from 0 to PROGRAMS - 1
*/
inline const DmxInstrument &DmxInstrumentBank::getProgram(int program) const
{
    return instruments.get(program);
}

/**
Whether a note of the channel 10 has an instrument
*/
inline bool DmxInstrumentBank::hasPercussion(int note) const
{
    return note >= FIRST_PERCUSSION_NOTE && note < FIRST_PERCUSSION_NOTE + PERCUSSIONS;
}

/**
The instrument of a note of the channel 10 that hasPercussion
*/
inline const DmxInstrument &DmxInstrumentBank::getPercussion(int note) const
{
    return instruments.get(PROGRAMS + note - FIRST_PERCUSSION_NOTE);
}

#endif
