#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"

namespace
{

const char *const FIELD_NAMES[] = {"tremoloVibrato", "attackDecay", "sustainRelease", "waveform", "scale", "level"};

} // namespace

constexpr int FmInstrumentPart::NONE;
constexpr int FmInstrumentPart::TREMOLO_VIBRATO;
constexpr int FmInstrumentPart::ATTACK_DECAY;
constexpr int FmInstrumentPart::SUSTAIN_RELEASE;
constexpr int FmInstrumentPart::WAVEFORM;
constexpr int FmInstrumentPart::SCALE;
constexpr int FmInstrumentPart::LEVEL;
constexpr int FmInstrumentPart::FIELDS;

FmInstrumentPart::FmInstrumentPart(FmInstrumentSection inSection, int inVoice, int inField)
    : section(inSection), voice(inVoice), field(inField)
{
}

FmInstrumentPart FmInstrumentPart::ofInstrument()
{
    return FmInstrumentPart(FmInstrumentSection::INSTRUMENT, NONE, NONE);
}

java::String FmInstrumentPart::getFieldName(int field)
{
    return FIELD_NAMES[field];
}

int FmInstrumentPart::findField(const java::String &name)
{
    for (int i = 0; i < FIELDS; i++)
    {
        if (name.equals(FIELD_NAMES[i]))
        {
            return i;
        }
    }
    return NONE;
}

bool FmInstrumentPart::isSection(FmInstrumentSection other, int inVoice) const
{
    return section == other && voice == inVoice;
}

bool FmInstrumentPart::isSameAs(const FmInstrumentPart &other) const
{
    return section == other.section && voice == other.voice && field == other.field;
}
