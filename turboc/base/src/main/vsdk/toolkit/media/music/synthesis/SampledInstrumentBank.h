#ifndef __VSDK_SAMPLED_INSTRUM_BANK__
#define __VSDK_SAMPLED_INSTRUM_BANK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

class SampledInstrument;

/**
The instruments of a synthesizer of samples: the ones that the files of a `SampledInstrumentMap` have. Several programs
may share a file, and so an instrument; the files are given one by one, and a program is silent until its file is there,
so that a music may have only the ones that it plays (`SampledInstrumentMap.getFilesOf`).

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledInstrumentBank`.
C++ port note: it owns the instruments.
*/
class SampledInstrumentBank
{
  private:
    SampledInstrumentMap map;
    ArrayList<String> files;
    ArrayList<SampledInstrument *> instruments;
    const SampledInstrument *programs[GeneralMidi::PROGRAMS];
    const SampledInstrument *percussions[GeneralMidi::KEYS];

    SampledInstrumentBank(const SampledInstrumentBank &other);
    SampledInstrumentBank &operator=(const SampledInstrumentBank &other);

  public:
    /**
    Without any instrument yet
    */
    explicit SampledInstrumentBank(const SampledInstrumentMap &inMap);
    ~SampledInstrumentBank();

    const SampledInstrumentMap &getMap() const;

    BOOLEAN hasFile(const String &file) const;

    /**
    The instrument of a file of the map, which had none
    */
    void addInstrument(const String &file, SampledInstrument *instrument);

    long getInstrumentCount() const;

    /**
    The file of an instrument, in the order in which they were added
    */
    const String &getFile(long index) const;

    const SampledInstrument &getInstrument(long index) const;

    /**
    The instrument of a program, or null
    */
    const SampledInstrument *getProgram(int program) const;

    /**
    The instrument of a key of the percussion channel, or null
    */
    const SampledInstrument *getPercussion(int key) const;
};

inline const SampledInstrumentMap &SampledInstrumentBank::getMap() const
{
    return map;
}

inline const SampledInstrument *SampledInstrumentBank::getProgram(int program) const
{
    return programs[program];
}

inline const SampledInstrument *SampledInstrumentBank::getPercussion(int key) const
{
    return percussions[key];
}

#endif
