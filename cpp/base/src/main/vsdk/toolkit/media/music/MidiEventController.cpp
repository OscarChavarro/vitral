#include "vsdk/toolkit/media/music/MidiEventController.h"

namespace
{

class MidiEventControllerFields
{
private:
    MidiEventController value;
    int number;
    /// BORROW: string constant; never deleted.
    const char *labelRef;

public:
    /// BORROW: `labelRef`: kept in attribute `labelRef`; string constant, never deleted.
    constexpr MidiEventControllerFields(MidiEventController value, int number, const char * labelRef)
        : value(value), number(number), labelRef(labelRef)
    {
    }

    MidiEventController getValue() const { return value; }
    int getNumber() const { return number; }
    /// BORROW (return): the attribute `labelRef`; never deleted by the caller.
    const char * getLabelRef() const { return labelRef; }
};

const MidiEventControllerFields FIELDS[MidiEventControllerUtil::COUNT] = {
    {MidiEventController::BANK, 0, "bank"},
    {MidiEventController::MODULATION, 1, "modulation"},
    {MidiEventController::VOLUME, 7, "volume"},
    {MidiEventController::PAN, 10, "pan"},
    {MidiEventController::EXPRESSION, 11, "expression"},
    {MidiEventController::BANK_LOW_BITS, 32, "bank, low bits"},
    {MidiEventController::SUSTAIN_PEDAL, 64, "sustain pedal"},
    {MidiEventController::SOFT_PEDAL, 67, "soft pedal"},
    {MidiEventController::REVERB, 91, "reverb"},
    {MidiEventController::CHORUS, 93, "chorus"},
    {MidiEventController::ALL_SOUNDS_OFF, 120, "all sounds off"},
    {MidiEventController::RESET_ALL, 121, "reset all controllers"},
    {MidiEventController::ALL_NOTES_OFF, 123, "all notes off"},
    {MidiEventController::MONO, 126, "mono"},
    {MidiEventController::POLY, 127, "poly"},
    {MidiEventController::OTHER, -1, "controller"},
    {MidiEventController::NONE, -1, ""},
};

} // namespace

constexpr int MidiEventControllerUtil::COUNT;

int MidiEventControllerUtil::getNumber(MidiEventController controller)
{
    return FIELDS[static_cast<int>(controller)].getNumber();
}

java::String MidiEventControllerUtil::getLabel(MidiEventController controller)
{
    return FIELDS[static_cast<int>(controller)].getLabelRef();
}

MidiEventController MidiEventControllerUtil::ofNumber(int number)
{
    for (int i = 0; i < COUNT; i++)
    {
        if (FIELDS[i].getNumber() == number)
        {
            return FIELDS[i].getValue();
        }
    }
    return MidiEventController::OTHER;
}
