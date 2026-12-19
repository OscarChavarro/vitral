#ifndef __VSDK_FM_INSTR_VIEW_PART__
#define __VSDK_FM_INSTR_VIEW_PART__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"

/**
A part of an `FmInstrumentView` that the pointer touches: one of its kinds, with the index of the instrument, of the
voice or of the key of the piano, or with what the diagram shows there

C++ port of Java's `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewPart`.
*/
class FmInstrumentViewPart
{
  private:
    FmInstrumentViewPartKind kind;
    int index;
    FmInstrumentPart element;

  public:
    FmInstrumentViewPart(FmInstrumentViewPartKind inKind, int inIndex, const FmInstrumentPart &inElement);

    static FmInstrumentViewPart of(FmInstrumentViewPartKind kind, int index);

    FmInstrumentViewPartKind getKind() const;

    /**
    The index of an INSTRUMENT, a VOICE or a KEY, or -1
    */
    int getIndex() const;

    /**
    What a part of DIAGRAM is of the instrument
    */
    const FmInstrumentPart &getElement() const;

    BOOLEAN isSameAs(const FmInstrumentViewPart &other) const;
};

inline FmInstrumentViewPartKind FmInstrumentViewPart::getKind() const
{
    return kind;
}

inline int FmInstrumentViewPart::getIndex() const
{
    return index;
}

inline const FmInstrumentPart &FmInstrumentViewPart::getElement() const
{
    return element;
}

#endif
