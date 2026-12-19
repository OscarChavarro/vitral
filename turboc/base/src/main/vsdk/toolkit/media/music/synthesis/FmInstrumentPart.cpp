#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"

static const char *const FIELD_NAMES[] = {"tremoloVibrato", "attackDecay", "sustainRelease",
                                          "waveform",       "scale",       "level"};

FmInstrumentPart::FmInstrumentPart(FmInstrumentSection inSection, int inVoice, int inField)
    : section(inSection), voice(inVoice), field(inField)
{
}

FmInstrumentPart FmInstrumentPart::ofInstrument()
{
    return FmInstrumentPart(FmInstrumentSection::INSTRUMENT, NONE, NONE);
}

String FmInstrumentPart::getFieldName(int field)
{
    return FIELD_NAMES[field];
}

int FmInstrumentPart::findField(const String &name)
{
    int i;

    for (i = 0; i < FIELDS; i++)
    {
        if (name.equals(FIELD_NAMES[i]))
        {
            return i;
        }
    }
    return NONE;
}

BOOLEAN FmInstrumentPart::isSection(FmInstrumentSection other, int inVoice) const
{
    return section == other && voice == inVoice;
}

BOOLEAN FmInstrumentPart::isSameAs(const FmInstrumentPart &other) const
{
    return section == other.section && voice == other.voice && field == other.field;
}
