package vsdk.toolkit.gui.music.pianoroll;

import java.util.ArrayList;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiEventController;
import vsdk.toolkit.media.music.MidiNote;
import vsdk.toolkit.media.music.MidiSequence;
import vsdk.toolkit.media.music.MidiTempoMap;
import vsdk.toolkit.media.music.MidiTrack;

/**
Makes the tracks of a `PianoRoll` from a `MidiSequence`: one for each channel of
MIDI, numbered from 1, with the name of its first instrument of General MIDI.
The index of an event is its place in `MidiSequence.getEventsInOrder`, which in
a sequence of one track is its place in that track.
*/
public final class MidiPianoRollTracks
{
    private MidiPianoRollTracks()
    {
    }

    /**
    The 16 tracks of a sequence: the channels that it does not use are empty
    */
    public static ArrayList<PianoRollTrack> tracksOf(MidiSequence sequence)
    {
        final MidiTrack track = new MidiTrack();
        final ArrayList<MidiEvent> events = sequence.getEventsInOrder();
        for ( int i = 0; i < events.size(); i++ ) {
            track.addEvent(events.get(i));
        }
        final MidiTempoMap map = new MidiTempoMap(sequence);
        final ArrayList<MidiNote> notes = MidiNote.notesOf(track);
        ArrayList<PianoRollTrack> tracks = new ArrayList<PianoRollTrack>();
        for ( int channel = 0; channel < GeneralMidi.CHANNELS; channel++ ) {
            tracks.add(trackOf(channel, track, notes, map));
        }
        return tracks;
    }

    private static PianoRollTrack trackOf(int channel, MidiTrack track, ArrayList<MidiNote> notes, MidiTempoMap map)
    {
        ArrayList<PianoRollNote> ownNotes = new ArrayList<PianoRollNote>();
        for ( int i = 0; i < notes.size(); i++ ) {
            final MidiNote note = notes.get(i);
            if ( note.getChannel() == channel ) {
                ownNotes.add(new PianoRollNote(note.getKey(), note.getVelocity(), map.getSeconds(note.getStartTick()),
                    map.getSeconds(note.getEndTick()), note.getEventIndex()));
            }
        }
        ArrayList<PianoRollMarker> markers = new ArrayList<PianoRollMarker>();
        final PianoRollValues volumes = new PianoRollValues(GeneralMidi.DEFAULT_VOLUME);
        final PianoRollValues pans = new PianoRollValues(GeneralMidi.CENTERED_PAN);
        int program = -1;
        for ( int i = 0; i < track.getEventCount(); i++ ) {
            final MidiEvent event = track.getEvent(i);
            if ( event.getChannel() != channel || event.isKeyPress() || event.isKeyRelease() ) {
                continue;
            }
            final double time = map.getSeconds(event.getTick());
            markers.add(new PianoRollMarker(time, event.describe(), i));
            if ( event.getCommand() == MidiEventCommand.PROGRAM_CHANGE && program < 0 ) {
                program = event.getData(0);
            }
            if ( event.getController() == MidiEventController.VOLUME ) {
                volumes.addChange(time, event.getData(1));
            }
            if ( event.getController() == MidiEventController.PAN ) {
                pans.addChange(time, event.getData(1));
            }
        }
        final boolean percussion = channel == GeneralMidi.PERCUSSION_CHANNEL;
        return new PianoRollTrack(channel + 1,
            percussion ? "Percussion" : GeneralMidi.getProgramName(Math.max(0, program)),
            percussion ? percussionNames() : new ArrayList<String>(), ownNotes, markers, volumes, pans);
    }

    private static ArrayList<String> percussionNames()
    {
        ArrayList<String> names = new ArrayList<String>();
        for ( int key = 0; key < GeneralMidi.KEYS; key++ ) {
            names.add(GeneralMidi.getPercussionName(key));
        }
        return names;
    }
}
