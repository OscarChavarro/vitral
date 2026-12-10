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
    enum { PROGRAMS = 128 };
    enum { PERCUSSIONS = 47 };
    /// The note of the first percussion instrument
    enum { FIRST_PERCUSSION_NOTE = 35 };

  private:
    ArrayList<DmxInstrument> instruments;

  public:
    /**
    instruments has the PROGRAMS instruments, then the PERCUSSIONS ones
    */
    explicit DmxInstrumentBank(const ArrayList<DmxInstrument> &inInstruments);

    long getCount() const;
    const DmxInstrument &getInstrument(long index) const;
    const DmxInstrument &getProgram(long program) const;
    BOOLEAN hasPercussion(long note) const;
    const DmxInstrument &getPercussion(long note) const;
};

inline DmxInstrumentBank::DmxInstrumentBank(const ArrayList<DmxInstrument> &inInstruments)
    : instruments(inInstruments)
{
}

inline long DmxInstrumentBank::getCount() const
{
    return ((long)(instruments.size()));
}

inline const DmxInstrument &DmxInstrumentBank::getInstrument(long index) const
{
    return instruments.get(index);
}

/**
The instrument of a General MIDI program, from 0 to PROGRAMS - 1
*/
inline const DmxInstrument &DmxInstrumentBank::getProgram(long program) const
{
    return instruments.get(program);
}

/**
Whether a note of the channel 10 has an instrument
*/
inline BOOLEAN DmxInstrumentBank::hasPercussion(long note) const
{
    return note >= FIRST_PERCUSSION_NOTE && note < FIRST_PERCUSSION_NOTE + PERCUSSIONS;
}

/**
The instrument of a note of the channel 10 that hasPercussion
*/
inline const DmxInstrument &DmxInstrumentBank::getPercussion(long note) const
{
    return instruments.get(PROGRAMS + note - FIRST_PERCUSSION_NOTE);
}

#endif
