#ifndef __VSDK_FM_INSTRUMENT_PART__
#define __VSDK_FM_INSTRUMENT_PART__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"

/**
A part of an `FmInstrument` that the user points to: the instrument, one of its
voices, or something inside a voice, as an operator or one of the registers that
the operator has in a chip of the OPL family

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmInstrumentPart`.
*/
class FmInstrumentPart
{
  public:
    enum { NONE = -1 };
    enum { TREMOLO_VIBRATO = 0 };
    enum { ATTACK_DECAY = 1 };
    enum { SUSTAIN_RELEASE = 2 };
    enum { WAVEFORM = 3 };
    enum { SCALE = 4 };
    enum { LEVEL = 5 };
    /// The registers of an operator
    enum { FIELDS = 6 };

  private:
    FmInstrumentSection section;
    int voice;
    int field;

  public:
    /**
    @param inVoice 0 or 1, or NONE for the whole instrument
    @param inField the register of an operator, or NONE
    */
    FmInstrumentPart(FmInstrumentSection inSection, int inVoice, int inField);

    static FmInstrumentPart ofInstrument();

    /**
    The part of a number of `getNumber`
    */
    static FmInstrumentPart ofNumber(int number);

    static String getFieldName(int field);

    /**
    The register with a name, or NONE
    */
    static int findField(const String &name);

    /**
    A number for each part, which is 0 for the whole instrument
    */
    int getNumber() const;

    FmInstrumentSection getSection() const;

    int getVoice() const;

    int getField() const;

    BOOLEAN isSection(FmInstrumentSection other, int inVoice) const;

    BOOLEAN isSameAs(const FmInstrumentPart &other) const;
};

inline FmInstrumentSection FmInstrumentPart::getSection() const
{
    return section;
}

inline int FmInstrumentPart::getVoice() const
{
    return voice;
}

inline int FmInstrumentPart::getField() const
{
    return field;
}

#endif
