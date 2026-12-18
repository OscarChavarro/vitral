import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { MidiEventCommand } from "../../../media/music/MidiEventCommand.js";
import { MidiEventController } from "../../../media/music/MidiEventController.js";
import { MidiNote } from "../../../media/music/MidiNote.js";
import type { MidiSequence } from "../../../media/music/MidiSequence.js";
import { MidiTempoMap } from "../../../media/music/MidiTempoMap.js";
import { MidiTrack } from "../../../media/music/MidiTrack.js";
import { PianoRollMarker } from "./PianoRollMarker.js";
import { PianoRollNote } from "./PianoRollNote.js";
import { PianoRollTrack } from "./PianoRollTrack.js";
import { PianoRollValues } from "./PianoRollValues.js";

/**
Port of `vsdk.toolkit.gui.music.pianoroll.MidiPianoRollTracks`.

Makes the tracks of a `PianoRoll` from a `MidiSequence`: one for each channel of
MIDI, numbered from 1, with the name of its first instrument of General MIDI.
The index of an event is its place in `MidiSequence.getEventsInOrder`, which in
a sequence of one track is its place in that track.
*/
export class MidiPianoRollTracks {
    private constructor() {}

    /**
    The 16 tracks of a sequence: the channels that it does not use are empty
    */
    public static tracksOf(sequence: MidiSequence): ArrayList<PianoRollTrack> {
        const track = new MidiTrack();
        const events = sequence.getEventsInOrder();
        for (let i = 0; i < events.size(); i++) {
            track.addEvent(events.get(i));
        }
        const map = new MidiTempoMap(sequence);
        const notes = MidiNote.notesOf(track);
        const tracks = new ArrayList<PianoRollTrack>();
        for (let channel = 0; channel < GeneralMidi.CHANNELS; channel++) {
            tracks.add(MidiPianoRollTracks.trackOf(channel, track, notes, map));
        }
        return tracks;
    }

    private static trackOf(
        channel: number,
        track: MidiTrack,
        notes: ArrayList<MidiNote>,
        map: MidiTempoMap,
    ): PianoRollTrack {
        const ownNotes = new ArrayList<PianoRollNote>();
        for (let i = 0; i < notes.size(); i++) {
            const note = notes.get(i);
            if (note.getChannel() === channel) {
                ownNotes.add(
                    new PianoRollNote(
                        note.getKey(),
                        note.getVelocity(),
                        map.getSeconds(note.getStartTick()),
                        map.getSeconds(note.getEndTick()),
                        note.getEventIndex(),
                    ),
                );
            }
        }
        const markers = new ArrayList<PianoRollMarker>();
        const volumes = new PianoRollValues(GeneralMidi.DEFAULT_VOLUME);
        const pans = new PianoRollValues(GeneralMidi.CENTERED_PAN);
        let program = -1;
        for (let i = 0; i < track.getEventCount(); i++) {
            const event = track.getEvent(i);
            if (event.getChannel() !== channel || event.isKeyPress() || event.isKeyRelease()) {
                continue;
            }
            const time = map.getSeconds(event.getTick());
            markers.add(new PianoRollMarker(time, event.describe(), i));
            if (event.getCommand() === MidiEventCommand.PROGRAM_CHANGE && program < 0) {
                program = event.getData(0);
            }
            if (event.getController() === MidiEventController.VOLUME) {
                volumes.addChange(time, event.getData(1));
            }
            if (event.getController() === MidiEventController.PAN) {
                pans.addChange(time, event.getData(1));
            }
        }
        const percussion = channel === GeneralMidi.PERCUSSION_CHANNEL;
        return new PianoRollTrack(
            channel + 1,
            percussion ? "Percussion" : GeneralMidi.getProgramName(Math.max(0, program)),
            percussion ? MidiPianoRollTracks.percussionNames() : new ArrayList<string>(),
            ownNotes,
            markers,
            volumes,
            pans,
        );
    }

    private static percussionNames(): ArrayList<string> {
        const names = new ArrayList<string>();
        for (let key = 0; key < GeneralMidi.KEYS; key++) {
            names.add(GeneralMidi.getPercussionName(key));
        }
        return names;
    }
}
