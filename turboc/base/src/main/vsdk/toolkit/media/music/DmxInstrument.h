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
    enum { FIXED_NOTE = 0x0001 };
    /// The flag of the instruments that play their two voices
    enum { DOUBLE_VOICE = 0x0004 };

  private:
    long flags;
    long fineTuning;
    long fixedNote;
    DmxOplVoice firstVoice;
    DmxOplVoice secondVoice;
    String name;

  public:
    // Only used by ArrayList
    DmxInstrument();
    DmxInstrument(long inFlags, long inFineTuning, long inFixedNote, const DmxOplVoice &inFirstVoice,
                  const DmxOplVoice &inSecondVoice, const String &inName);

    long getFlags() const;
    BOOLEAN isFixedNote() const;
    BOOLEAN isDoubleVoice() const;
    long getFineTuning() const;
    long getFixedNote() const;
    const DmxOplVoice &getFirstVoice() const;
    const DmxOplVoice &getSecondVoice() const;
    const String &getName() const;
};

/**
A silent instrument without a name, for the lists
*/
inline DmxInstrument::DmxInstrument()
    : flags(0), fineTuning(0), fixedNote(0), firstVoice(), secondVoice(), name()
{
}

inline DmxInstrument::DmxInstrument(long inFlags, long inFineTuning, long inFixedNote, const DmxOplVoice &inFirstVoice,
                                    const DmxOplVoice &inSecondVoice, const String &inName)
    : flags(inFlags), fineTuning(inFineTuning), fixedNote(inFixedNote), firstVoice(inFirstVoice),
      secondVoice(inSecondVoice), name(inName)
{
}

inline long DmxInstrument::getFlags() const
{
    return flags;
}

inline BOOLEAN DmxInstrument::isFixedNote() const
{
    return (flags & FIXED_NOTE) != 0;
}

inline BOOLEAN DmxInstrument::isDoubleVoice() const
{
    return (flags & DOUBLE_VOICE) != 0;
}

/**
The tuning of the second voice: 128 is the same pitch as the first one
*/
inline long DmxInstrument::getFineTuning() const
{
    return fineTuning;
}

/**
The note of an instrument with FIXED_NOTE
*/
inline long DmxInstrument::getFixedNote() const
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

inline const String &DmxInstrument::getName() const
{
    return name;
}

#endif
