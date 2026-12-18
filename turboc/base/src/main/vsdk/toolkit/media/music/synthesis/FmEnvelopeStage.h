#ifndef __VSDK_FM_ENVELOPE_STAGE__
#define __VSDK_FM_ENVELOPE_STAGE__

#include "vsdk/toolkit/common/VSDK.h"

/**
Where the sound of an operator is in its `FmEnvelope`

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmEnvelopeStage`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`FmEnvelopeStage::X` syntax.
*/
class FmEnvelopeStage
{
  public:
    enum Value
    {
        ATTACK,
        DECAY,
        SUSTAIN,
        RELEASE,
        /// It is not heard
        OFF
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 5 };

    FmEnvelopeStage(Value v) : value(v)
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
