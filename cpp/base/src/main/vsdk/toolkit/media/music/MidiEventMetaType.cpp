#include "vsdk/toolkit/media/music/MidiEventMetaType.h"

namespace
{

class MidiEventMetaTypeFields
{
private:
    MidiEventMetaType value;
    int number;

public:
    constexpr MidiEventMetaTypeFields(MidiEventMetaType value, int number)
        : value(value), number(number)
    {
    }

    MidiEventMetaType getValue() const { return value; }
    int getNumber() const { return number; }
};

const MidiEventMetaTypeFields FIELDS[MidiEventMetaTypeUtil::COUNT] = {
    {MidiEventMetaType::TRACK_NAME, 0x03}, {MidiEventMetaType::END_OF_TRACK, 0x2F}, {MidiEventMetaType::TEMPO, 0x51},
    {MidiEventMetaType::OTHER, -1},        {MidiEventMetaType::NONE, -1},
};

} // namespace

constexpr int MidiEventMetaTypeUtil::COUNT;

int MidiEventMetaTypeUtil::getNumber(MidiEventMetaType type)
{
    return FIELDS[static_cast<int>(type)].getNumber();
}

MidiEventMetaType MidiEventMetaTypeUtil::ofNumber(int number)
{
    for (int i = 0; i < COUNT; i++)
    {
        if (FIELDS[i].getNumber() == number)
        {
            return FIELDS[i].getValue();
        }
    }
    return MidiEventMetaType::OTHER;
}
