#ifndef __VSDK_FM_INSTRUMENT_SECTION__
#define __VSDK_FM_INSTRUMENT_SECTION__

#include "vsdk/toolkit/common/VSDK.h"

/**
The sections of an `FmInstrument` that an `FmInstrumentPart` names

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmInstrumentSection`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`FmInstrumentSection::X` syntax.
*/
class FmInstrumentSection
{
  public:
    enum Value
    {
        INSTRUMENT,
        VOICE,
        MODULATOR,
        CARRIER,
        /// How the modulator moves its own phase and the one of the carrier
        FEEDBACK,
        KEY_OFFSET
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 6 };

    FmInstrumentSection(Value v) : value(v)
    {
    }

    operator Value() const
    {
        return value;
    }

  private:
    Value value;
};

#endif
