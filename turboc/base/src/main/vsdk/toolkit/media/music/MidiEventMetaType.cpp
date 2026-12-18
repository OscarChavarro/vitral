#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/MidiEventMetaType.h"

/**
The fields of a constant of MidiEventMetaType
*/
struct MidiEventMetaTypeFields
{
    int number;
};

/// The fields of each constant, in the order of the constants
static const MidiEventMetaTypeFields FIELDS[MidiEventMetaType::COUNT] = {{0x03}, {0x2F}, {0x51}, {-1}, {-1}};

int MidiEventMetaType::getNumber() const
{
    return FIELDS[value].number;
}

MidiEventMetaType MidiEventMetaType::ofNumber(int number)
{
    long i;
    for (i = 0; i < COUNT; i++)
    {
        if (FIELDS[i].number == number)
        {
            return (MidiEventMetaType::Value)i;
        }
    }
    return MidiEventMetaType::OTHER;
}
