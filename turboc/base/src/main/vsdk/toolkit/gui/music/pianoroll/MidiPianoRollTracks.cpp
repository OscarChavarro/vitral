#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/pianoroll/MidiPianoRollTracks.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollMarker.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollNote.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollValues.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiNote.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

ArrayList<PianoRollTrack> MidiPianoRollTracks::tracksOf(const MidiSequence &sequence)
{
    long i;
    int channel;
    MidiTrack track;
    const ArrayList<MidiEvent> events = sequence.getEventsInOrder();
    for (i = 0; i < events.size(); i++)
    {
        track.addEvent(events.get(i));
    }
    const MidiTempoMap map(sequence);
    const ArrayList<MidiNote> notes = MidiNote::notesOf(track);
    ArrayList<PianoRollTrack> tracks;
    for (channel = 0; channel < GeneralMidi::CHANNELS; channel++)
    {
        tracks.add(trackOf(channel, track, notes, map));
    }
    return tracks;
}

PianoRollTrack MidiPianoRollTracks::trackOf(int channel, const MidiTrack &track, const ArrayList<MidiNote> &notes,
                                            const MidiTempoMap &map)
{
    long i;
    ArrayList<PianoRollNote> ownNotes;
    for (i = 0; i < notes.size(); i++)
    {
        const MidiNote &note = notes.get(i);
        if (note.getChannel() == channel)
        {
            ownNotes.add(PianoRollNote(note.getKey(), note.getVelocity(), map.getSeconds(note.getStartTick()),
                                       map.getSeconds(note.getEndTick()), note.getEventIndex()));
        }
    }
    ArrayList<PianoRollMarker> markers;
    PianoRollValues volumes(GeneralMidi::DEFAULT_VOLUME);
    PianoRollValues pans(GeneralMidi::CENTERED_PAN);
    int program = -1;
    for (i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        if (event.getChannel() != channel || event.isKeyPress() || event.isKeyRelease())
        {
            continue;
        }
        const double time = map.getSeconds(event.getTick());
        markers.add(PianoRollMarker(time, event.describe(), i));
        if (event.getCommand() == MidiEventCommand::PROGRAM_CHANGE && program < 0)
        {
            program = event.getData(0);
        }
        if (event.getController() == MidiEventController::VOLUME)
        {
            volumes.addChange(time, event.getData(1));
        }
        if (event.getController() == MidiEventController::PAN)
        {
            pans.addChange(time, event.getData(1));
        }
    }
    String name;
    ArrayList<String> keyNames;
    if (channel == GeneralMidi::PERCUSSION_CHANNEL)
    {
        name = "Percussion";
        keyNames = percussionNames();
    }
    else
    {
        name = GeneralMidi::getProgramName(Math::max(0, program));
    }
    return PianoRollTrack(channel + 1, name, keyNames, ownNotes, markers, volumes, pans);
}

ArrayList<String> MidiPianoRollTracks::percussionNames()
{
    int key;
    ArrayList<String> names;
    for (key = 0; key < GeneralMidi::KEYS; key++)
    {
        names.add(GeneralMidi::getPercussionName(key));
    }
    return names;
}
