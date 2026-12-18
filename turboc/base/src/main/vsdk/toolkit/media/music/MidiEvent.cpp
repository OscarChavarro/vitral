#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"

MidiEvent::MidiEvent() : tick(0), command(MidiEventCommand::UNKNOWN), channel(-1), metaNumber(-1), data()
{
}

MidiEvent::MidiEvent(long inTick, MidiEventCommand inCommand, int inChannel, int inMetaNumber,
                     const ArrayList<int> &inData)
    : tick(inTick), command(inCommand), channel(inChannel), metaNumber(inMetaNumber), data(inData)
{
}

MidiEvent MidiEvent::ofChannel(long tick, MidiEventCommand command, int channel, int first, int second)
{
    ArrayList<int> numbers;
    numbers.add(first);
    if (command.getNumberCount() > 1)
    {
        numbers.add(second);
    }
    return MidiEvent(tick, command, channel, -1, numbers);
}

MidiEvent MidiEvent::ofController(long tick, int channel, MidiEventController controller, int value)
{
    return ofChannel(tick, MidiEventCommand::CONTROL_CHANGE, channel, controller.getNumber(), value);
}

MidiEvent MidiEvent::ofMeta(long tick, MidiEventMetaType type, const ArrayList<int> &bytes)
{
    return ofMetaNumber(tick, type.getNumber(), bytes);
}

MidiEvent MidiEvent::ofMetaNumber(long tick, int number, const ArrayList<int> &bytes)
{
    return MidiEvent(tick, MidiEventCommand::META, -1, number, bytes);
}

MidiEvent MidiEvent::ofSystemExclusive(long tick, MidiEventCommand command, const ArrayList<int> &bytes)
{
    return MidiEvent(tick, command, -1, -1, bytes);
}

int MidiEvent::getStatus() const
{
    if (isOfChannel())
    {
        return command.getStatus() | channel;
    }
    return command.getStatus();
}

BOOLEAN MidiEvent::isOfChannel() const
{
    return command.isOfChannel();
}

MidiEventMetaType MidiEvent::getMetaType() const
{
    if (command == MidiEventCommand::META)
    {
        return MidiEventMetaType::ofNumber(metaNumber);
    }
    return MidiEventMetaType::NONE;
}

MidiEventController MidiEvent::getController() const
{
    if (command == MidiEventCommand::CONTROL_CHANGE)
    {
        return MidiEventController::ofNumber(data.get(0));
    }
    return MidiEventController::NONE;
}

long MidiEvent::getDataCount() const
{
    return data.size();
}

int MidiEvent::getData(long index) const
{
    return data.get(index);
}

BOOLEAN MidiEvent::isKeyPress() const
{
    return command == MidiEventCommand::NOTE_ON && data.get(1) > 0;
}

BOOLEAN MidiEvent::isKeyRelease() const
{
    return command == MidiEventCommand::NOTE_OFF || (command == MidiEventCommand::NOTE_ON && data.get(1) == 0);
}

int MidiEvent::getBend() const
{
    return data.get(0) | (data.get(1) << 7);
}

long MidiEvent::getTempo() const
{
    if (data.size() < 3)
    {
        return MidiTempoMap::DEFAULT_TEMPO;
    }
    return ((long)data.get(0) << 16) | ((long)data.get(1) << 8) | data.get(2);
}

String MidiEvent::getText() const
{
    long i;
    StringBuilder text;
    for (i = 0; i < data.size(); i++)
    {
        text.append((char)data.get(i));
    }
    return text.toString();
}

String MidiEvent::describe() const
{
    String text;
    if (isOfChannel())
    {
        text += "channel ";
        text += String::valueOf(channel + 1);
        text += ": ";
        text += describeMessage();
        return text;
    }
    if (command != MidiEventCommand::META)
    {
        text += "system exclusive, ";
        text += String::valueOf(data.size());
        text += " bytes";
        return text;
    }
    switch (getMetaType())
    {
    case MidiEventMetaType::TRACK_NAME:
        text += "track name ";
        text += getText();
        break;
    case MidiEventMetaType::END_OF_TRACK:
        text += "end of track";
        break;
    case MidiEventMetaType::TEMPO:
        text += "tempo ";
        text += String::valueOf(getTempo());
        text += " microseconds per quarter note";
        break;
    default:
        text += "meta event ";
        text += String::valueOf(metaNumber);
        text += ", ";
        text += String::valueOf(data.size());
        text += " bytes";
        break;
    }
    return text;
}

String MidiEvent::describeMessage() const
{
    String text;
    switch (command)
    {
    case MidiEventCommand::NOTE_OFF:
        text += "note off ";
        text += GeneralMidi::getKeyName(channel, data.get(0));
        break;
    case MidiEventCommand::NOTE_ON:
        text += "note on ";
        text += GeneralMidi::getKeyName(channel, data.get(0));
        text += ", velocity ";
        text += String::valueOf(data.get(1));
        break;
    case MidiEventCommand::KEY_PRESSURE:
        text += "key pressure ";
        text += GeneralMidi::getKeyName(channel, data.get(0));
        text += ", ";
        text += String::valueOf(data.get(1));
        break;
    case MidiEventCommand::CONTROL_CHANGE:
        text += describeController();
        text += " ";
        text += String::valueOf(data.get(1));
        break;
    case MidiEventCommand::PROGRAM_CHANGE:
        text += "program ";
        text += String::valueOf(data.get(0));
        text += " ";
        text += GeneralMidi::getProgramName(data.get(0));
        break;
    case MidiEventCommand::CHANNEL_PRESSURE:
        text += "channel pressure ";
        text += String::valueOf(data.get(0));
        break;
    default:
        text += "pitch bend ";
        text += String::valueOf(getBend() - GeneralMidi::CENTERED_BEND);
        break;
    }
    return text;
}

String MidiEvent::describeController() const
{
    const MidiEventController controller = getController();
    String text = controller.getLabel();
    if (controller == MidiEventController::OTHER)
    {
        text += " ";
        text += String::valueOf(data.get(0));
    }
    return text;
}
