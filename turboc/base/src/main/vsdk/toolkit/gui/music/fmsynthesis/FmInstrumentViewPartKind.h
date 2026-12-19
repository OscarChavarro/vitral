#ifndef __VSDK_FM_INSTR_VIEW_PARTKIND__
#define __VSDK_FM_INSTR_VIEW_PARTKIND__

#include "vsdk/toolkit/common/VSDK.h"

/**
The kinds of the parts of an `FmInstrumentView` that the pointer touches (`FmInstrumentViewPart`)

C++ port of Java's `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewPartKind`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`FmInstrumentViewPartKind::X` syntax.
*/
class FmInstrumentViewPartKind
{
  public:
    enum Value
    {
        NONE,
        // The bar of the instrument
        PROGRAMS,
        PERCUSSIONS,
        PREVIOUS,
        NEXT,
        VOICE,
        // The list of instruments
        INSTRUMENT,
        LIST_SCROLL,
        // The diagram: what it shows of the instrument
        DIAGRAM,
        // The bar of the piano, the wave and the piano
        OCTAVE_DOWN,
        OCTAVE_UP,
        WAVE,
        KEY
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 13 };

    FmInstrumentViewPartKind(Value v) : value(v)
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
