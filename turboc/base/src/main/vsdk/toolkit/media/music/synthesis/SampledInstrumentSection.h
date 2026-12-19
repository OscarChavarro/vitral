#ifndef __VSDK_SAMPLED_INSTR_SECTION__
#define __VSDK_SAMPLED_INSTR_SECTION__

#include "vsdk/toolkit/common/VSDK.h"

/**
The sections of a `SampledInstrument` that a `SampledInstrumentPart` names

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledInstrumentSection`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`SampledInstrumentSection::X` syntax.
*/
class SampledInstrumentSection
{
  public:
    enum Value
    {
        INSTRUMENT,
        /// A sound of the instrument, with all that it has
        REGION,
        /// The pitch that was recorded
        ROOT,
        SAMPLES,
        RATE,
        LOOP,
        ENVELOPE,
        TREMOLO,
        VIBRATO,
        /// The keys that play the region
        KEYS,
        SCALE,
        BALANCE
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 12 };

    SampledInstrumentSection(Value v) : value(v)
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
