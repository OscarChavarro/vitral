#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"

/// No voice, and the two voices
static const int PLACES_OF_VOICE = 3;
/// BORROW: string constants; never deleted.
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

FmInstrumentPart FmInstrumentPart::ofNumber(int number)
{
    const int parts = number / (FIELDS + 1);
    return FmInstrumentPart((FmInstrumentSection::Value)(parts / PLACES_OF_VOICE), parts % PLACES_OF_VOICE - 1,
                            number % (FIELDS + 1) - 1);
}

int FmInstrumentPart::getNumber() const
{
    return ((int)section * PLACES_OF_VOICE + voice + 1) * (FIELDS + 1) + field + 1;
}

BOOLEAN FmInstrumentPart::isSection(FmInstrumentSection other, int inVoice) const
{
    return section == other && voice == inVoice;
}

BOOLEAN FmInstrumentPart::isSameAs(const FmInstrumentPart &other) const
{
    return section == other.section && voice == other.voice && field == other.field;
}
