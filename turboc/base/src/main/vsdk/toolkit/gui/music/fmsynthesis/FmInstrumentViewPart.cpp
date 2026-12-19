#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"

FmInstrumentViewPart::FmInstrumentViewPart(FmInstrumentViewPartKind inKind, int inIndex,
                                           const FmInstrumentPart &inElement)
    : kind(inKind), index(inIndex), element(inElement)
{
}

FmInstrumentViewPart FmInstrumentViewPart::of(FmInstrumentViewPartKind kind, int index)
{
    return FmInstrumentViewPart(kind, index, FmInstrumentPart::ofInstrument());
}

BOOLEAN FmInstrumentViewPart::isSameAs(const FmInstrumentViewPart &other) const
{
    return kind == other.kind && index == other.index && element.isSameAs(other.element);
}
