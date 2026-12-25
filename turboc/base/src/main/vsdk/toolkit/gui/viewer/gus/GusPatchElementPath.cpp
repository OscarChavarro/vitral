#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/gus/GusPatchElementPath.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"

const char *const GusPatchElementPath::INSTRUMENT = "gusPatch.patch";

/// BORROW: string constant; never deleted.
static const char *const REGION = "gusPatch.patch.layers.layer[0].regions.region[";
/// More digits than these ones are not an index
static const int MAXIMUM_DIGITS = 6;
static const int FIELD_COUNT = 14;
/// The fields of a region and their sections; the first field of a section is the one of its path
/// BORROW: string constant; never deleted.
static const char *const FIELDS[FIELD_COUNT] = {"rootFrequency", "samples",  "sampleRate", "loopStart",    "loopEnd",
                                         "loopFractions", "envelope", "tremolo",    "vibrato",      "lowFrequency",
                                         "highFrequency", "scale",    "scaleKey",   "balance"};
static const SampledInstrumentSection SECTIONS[FIELD_COUNT] = {
    SampledInstrumentSection::ROOT,     SampledInstrumentSection::SAMPLES, SampledInstrumentSection::RATE,
    SampledInstrumentSection::LOOP,     SampledInstrumentSection::LOOP,    SampledInstrumentSection::LOOP,
    SampledInstrumentSection::ENVELOPE, SampledInstrumentSection::TREMOLO, SampledInstrumentSection::VIBRATO,
    SampledInstrumentSection::KEYS,     SampledInstrumentSection::KEYS,    SampledInstrumentSection::SCALE,
    SampledInstrumentSection::SCALE,    SampledInstrumentSection::BALANCE};

static BOOLEAN isDigit(char c)
{
    return c >= '0' && c <= '9';
}

static BOOLEAN isOfAName(char c)
{
    return isDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

SampledInstrumentPart GusPatchElementPath::partOf(const String &elementName)
{
    int i;

    if (!elementName.startsWith(REGION))
    {
        return SampledInstrumentPart::ofInstrument();
    }
    const int length = elementName.length();
    const int start = String(REGION).length();
    int index = 0;
    int place = start;
    while (place < length && place - start < MAXIMUM_DIGITS && isDigit(elementName.charAt(place)))
    {
        index = 10 * index + (elementName.charAt(place) - '0');
        place++;
    }
    if (place == start || place >= length || elementName.charAt(place) != ']')
    {
        return SampledInstrumentPart::ofInstrument();
    }
    place++;
    String field;
    if (place < length && elementName.charAt(place) == '.')
    {
        int end = place + 1;
        while (end < length && isOfAName(elementName.charAt(end)))
        {
            end++;
        }
        field = elementName.substring(place + 1, end);
    }
    SampledInstrumentSection section = SampledInstrumentSection::REGION;
    for (i = 0; i < FIELD_COUNT; i++)
    {
        if (field.equals(FIELDS[i]))
        {
            section = SECTIONS[i];
        }
    }
    return SampledInstrumentPart(section, index);
}

String GusPatchElementPath::pathOf(const SampledInstrumentPart &part)
{
    int i;

    if (part.getRegion() == SampledInstrumentPart::NONE)
    {
        return INSTRUMENT;
    }
    String path(REGION);
    path += String::valueOf(part.getRegion());
    path += "]";
    for (i = 0; i < FIELD_COUNT; i++)
    {
        if (SECTIONS[i] == part.getSection())
        {
            path += ".";
            path += FIELDS[i];
            return path;
        }
    }
    return path;
}
