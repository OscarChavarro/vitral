#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

SampledInstrumentMap::SampledInstrumentMap()
{
    long i;
    for (i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programFiles[i] = "";
    }
    for (i = 0; i < GeneralMidi::KEYS; i++)
    {
        percussionFiles[i] = "";
    }
}

const String &SampledInstrumentMap::getProgramFile(int program) const
{
    return programFiles[program];
}

void SampledInstrumentMap::setProgramFile(int program, const String &file)
{
    programFiles[program] = file;
}

const String &SampledInstrumentMap::getPercussionFile(int key) const
{
    return percussionFiles[key];
}

void SampledInstrumentMap::setPercussionFile(int key, const String &file)
{
    percussionFiles[key] = file;
}

void SampledInstrumentMap::addOnce(ArrayList<String> &files, const String &file)
{
    long i;

    if (file.isEmpty())
    {
        return;
    }
    for (i = 0; i < files.size(); i++)
    {
        if (files.get(i).equals(file))
        {
            return;
        }
    }
    files.add(file);
}

ArrayList<String> SampledInstrumentMap::getFiles() const
{
    ArrayList<String> files;
    int i;

    for (i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        addOnce(files, programFiles[i]);
    }
    for (i = 0; i < GeneralMidi::KEYS; i++)
    {
        addOnce(files, percussionFiles[i]);
    }
    return files;
}

ArrayList<String> SampledInstrumentMap::getFilesOf(const MidiSequence &sequence) const
{
    ArrayList<String> files;
    const ArrayList<MidiEvent> events = sequence.getEventsInOrder();
    int programs[GeneralMidi::CHANNELS];
    long i;

    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        programs[i] = 0;
    }
    for (i = 0; i < events.size(); i++)
    {
        const MidiEvent &event = events.get(i);
        if (!event.isOfChannel())
        {
            continue;
        }
        const int channel = event.getChannel();
        if (event.getCommand() == MidiEventCommand::PROGRAM_CHANGE)
        {
            programs[channel] = event.getData(0);
        }
        else if (event.isKeyPress())
        {
            addOnce(files, channel == GeneralMidi::PERCUSSION_CHANNEL ? percussionFiles[event.getData(0)]
                                                                      : programFiles[programs[channel]]);
        }
    }
    return files;
}
