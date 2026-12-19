#ifndef __VSDK_INSTR_VIEW_PARTKIND__
#define __VSDK_INSTR_VIEW_PARTKIND__

#include "vsdk/toolkit/common/VSDK.h"

/**
The kinds of the parts of an `InstrumentView` that the pointer touches (`InstrumentViewPart`)

C++ port of Java's `vsdk.toolkit.gui.music.InstrumentViewPartKind`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`InstrumentViewPartKind::X` syntax.
*/
class InstrumentViewPartKind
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
        TAB,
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

    InstrumentViewPartKind(Value v) : value(v)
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
