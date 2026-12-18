#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPart.h"

PianoRollPart::PianoRollPart(PianoRollPartKind inKind, int inTrack, long inElement)
    : kind(inKind), track(inTrack), element(inElement)
{
}

BOOLEAN PianoRollPart::isSameAs(const PianoRollPart &other) const
{
    return kind == other.kind && track == other.track && element == other.element;
}
