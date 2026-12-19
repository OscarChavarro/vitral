#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"

static const int SECTIONS = SampledInstrumentSection::COUNT;

SampledInstrumentPart::SampledInstrumentPart(SampledInstrumentSection inSection, int inRegion)
    : section(inSection), region(inRegion)
{
}

SampledInstrumentPart SampledInstrumentPart::ofInstrument()
{
    return SampledInstrumentPart(SampledInstrumentSection::INSTRUMENT, NONE);
}

SampledInstrumentPart SampledInstrumentPart::ofNumber(int number)
{
    return SampledInstrumentPart((SampledInstrumentSection::Value)(number % SECTIONS), number / SECTIONS - 1);
}

int SampledInstrumentPart::getNumber() const
{
    return (region + 1) * SECTIONS + (int)section;
}

BOOLEAN SampledInstrumentPart::isSameAs(const SampledInstrumentPart &other) const
{
    return section == other.section && region == other.region;
}
