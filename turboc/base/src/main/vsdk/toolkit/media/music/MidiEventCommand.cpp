#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"

/**
The fields of a constant of MidiEventCommand

C++ port note: the attributes are public because the static table `FIELDS` is
initialized as an aggregate (this dialect allows it only without constructors
and private attributes), so the compiler fills it and no code runs before
`main`.
*/
struct MidiEventCommandFields
{
    int status;
    int numberCount;
};

/// The fields of each constant, in the order of the constants
static const MidiEventCommandFields FIELDS[MidiEventCommand::COUNT] = {{0x80, 2}, {0x90, 2}, {0xA0, 2}, {0xB0, 2},
                                                                       {0xC0, 1}, {0xD0, 1}, {0xE0, 2}, {0xF0, 0},
                                                                       {0xF7, 0}, {0xFF, 0}, {0, 0}};

static const int COMMAND_BITS = 0xF0;

int MidiEventCommand::getStatus() const
{
    return FIELDS[value].status;
}

int MidiEventCommand::getNumberCount() const
{
    return FIELDS[value].numberCount;
}

BOOLEAN MidiEventCommand::isOfChannel() const
{
    return FIELDS[value].numberCount > 0;
}

MidiEventCommand MidiEventCommand::ofStatus(int status)
{
    long i;
    int wanted = status;
    if (status < FIELDS[SYSTEM_EXCLUSIVE].status)
    {
        wanted = status & COMMAND_BITS;
    }
    for (i = 0; i < COUNT; i++)
    {
        if (FIELDS[i].status == wanted)
        {
            return (MidiEventCommand::Value)i;
        }
    }
    return MidiEventCommand::UNKNOWN;
}
