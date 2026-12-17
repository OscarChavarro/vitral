#ifndef __VSDK_DMX_INSTRUMENT__
#define __VSDK_DMX_INSTRUMENT__

#include "java/lang/String.h"

#include "vsdk/toolkit/media/music/DmxOplVoice.h"

/**
An instrument of the OPL music of DMX: one or two voices, the flags that choose how they play, and its name
*/
class DmxInstrument
{
  public:
    /// The flag of the instruments that always play the same note (most of the percussion)
    static constexpr int FIXED_NOTE = 0x0001;
    /// The flag of the instruments that play their two voices
    static constexpr int DOUBLE_VOICE = 0x0004;

  private:
    int flags;
    int fineTuning;
    int fixedNote;
    DmxOplVoice firstVoice;
    DmxOplVoice secondVoice;
    java::String name;

  public:
    // Only used by ArrayList
    DmxInstrument();
    DmxInstrument(int inFlags, int inFineTuning, int inFixedNote, const DmxOplVoice &inFirstVoice,
                  const DmxOplVoice &inSecondVoice, const java::String &inName);

    int getFlags() const;
    bool isFixedNote() const;
    bool isDoubleVoice() const;
    int getFineTuning() const;
    int getFixedNote() const;
    const DmxOplVoice &getFirstVoice() const;
    const DmxOplVoice &getSecondVoice() const;
    const java::String &getName() const;
};

/**
A silent instrument without a name, for the lists
*/
inline DmxInstrument::DmxInstrument()
    : flags(0), fineTuning(0), fixedNote(0), firstVoice(), secondVoice(), name()
{
}

inline DmxInstrument::DmxInstrument(int inFlags, int inFineTuning, int inFixedNote, const DmxOplVoice &inFirstVoice,
                                    const DmxOplVoice &inSecondVoice, const java::String &inName)
    : flags(inFlags), fineTuning(inFineTuning), fixedNote(inFixedNote), firstVoice(inFirstVoice),
      secondVoice(inSecondVoice), name(inName)
{
}

inline int DmxInstrument::getFlags() const
{
    return flags;
}

inline bool DmxInstrument::isFixedNote() const
{
    return (flags & FIXED_NOTE) != 0;
}

inline bool DmxInstrument::isDoubleVoice() const
{
    return (flags & DOUBLE_VOICE) != 0;
}

/**
The tuning of the second voice: 128 is the same pitch as the first one
*/
inline int DmxInstrument::getFineTuning() const
{
    return fineTuning;
}

/**
The note of an instrument with FIXED_NOTE
*/
inline int DmxInstrument::getFixedNote() const
{
    return fixedNote;
}

inline const DmxOplVoice &DmxInstrument::getFirstVoice() const
{
    return firstVoice;
}

/**
The voice played too by an instrument with DOUBLE_VOICE
*/
inline const DmxOplVoice &DmxInstrument::getSecondVoice() const
{
    return secondVoice;
}

inline const java::String &DmxInstrument::getName() const
{
    return name;
}

#endif
