#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"

/**
The fields of a constant of MidiEventController

C++ port note: the attributes are public because the static table `FIELDS` is
initialized as an aggregate (this dialect allows it only without constructors
and private attributes), so the compiler fills it and no code runs before
`main`.
*/
struct MidiEventControllerFields
{
    int number;
    /// BORROW: string constant; never deleted.
    const char *labelRef;
};

/// The fields of each constant, in the order of the constants
static const MidiEventControllerFields FIELDS[MidiEventController::COUNT] = {{0, "bank"},
                                                                             {1, "modulation"},
                                                                             {7, "volume"},
                                                                             {10, "pan"},
                                                                             {11, "expression"},
                                                                             {32, "bank, low bits"},
                                                                             {64, "sustain pedal"},
                                                                             {67, "soft pedal"},
                                                                             {91, "reverb"},
                                                                             {93, "chorus"},
                                                                             {120, "all sounds off"},
                                                                             {121, "reset all controllers"},
                                                                             {123, "all notes off"},
                                                                             {126, "mono"},
                                                                             {127, "poly"},
                                                                             {-1, "controller"},
                                                                             {-1, ""}};

int MidiEventController::getNumber() const
{
    return FIELDS[value].number;
}

String MidiEventController::getLabel() const
{
    return FIELDS[value].labelRef;
}

MidiEventController MidiEventController::ofNumber(int number)
{
    long i;
    for (i = 0; i < COUNT; i++)
    {
        if (FIELDS[i].number == number)
        {
            return (MidiEventController::Value)i;
        }
    }
    return MidiEventController::OTHER;
}
