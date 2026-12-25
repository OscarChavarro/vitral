package vsdk.toolkit.io.music.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiEventController;
import vsdk.toolkit.media.music.MidiEventMetaType;
import vsdk.toolkit.media.music.MidiSequence;
import vsdk.toolkit.media.music.MidiTrack;

/**
Reads the music lumps of the WAD files of the Doom engine (D_*, in the MUS
format of the DMX sound library), and gives them as MIDI: whatever uses the
music knows only the events of `MidiSequence`.

A lump has a header (`MusHeader`) and a score: events of 16 channels, the last
one for the percussion. Each event is a descriptor byte (whether it is the
last one at its time, its kind and its channel), its data, and after the last
one of a time the ticks to the next ones, 140 in a second. Each event is read
inside a label named event whose text is the MIDI event that it becomes.

The events are converted as the mus2mid of Chocolate Doom does: 70 ticks per
quarter note, the MUS channels on the first free MIDI channels (but the
percussion on channel 9), an "all notes off" at the first use of a channel,
and the controller values over 127 made 127. As that converter, a reader keeps
the last velocity of each MIDI channel from one score to the next: the
velocities of a score that does not give them are the ones of the scores read
before.
*/
public class MusPersistence
{
    public static final int HEADER_SIZE = 16;
    public static final int CHANNELS = 16;
    public static final int DIVISION = 70;
    public static final int MUS_PERCUSSION = 15;

    // The parts of the descriptor of an event
    private static final int LAST_OF_ITS_TIME = 0x80;
    private static final int KIND_MASK = 0x70;
    private static final int CHANNEL_MASK = 0x0F;
    // The kinds of events of MUS
    private static final int RELEASE_KEY = 0x00;
    private static final int PRESS_KEY = 0x10;
    private static final int PITCH_WHEEL = 0x20;
    private static final int SYSTEM_EVENT = 0x30;
    private static final int CHANGE_CONTROLLER = 0x40;
    private static final int SCORE_END = 0x60;
    /// The bit of a key that says that its velocity follows, and of a delay that has more bytes
    private static final int MORE = 0x80;
    // The controllers of MUS: the first one is the program, the next ones have a value, and the last ones do not
    private static final int PROGRAM_CONTROLLER = 0;
    private static final int LAST_VALUE_CONTROLLER = 9;
    private static final int FIRST_SYSTEM_CONTROLLER = 10;
    private static final int LAST_SYSTEM_CONTROLLER = 14;
    // The MIDI controllers of the MUS ones
    private static final int[] CONTROLLERS = { 0x00, 0x20, 0x01, 0x07, 0x0A, 0x0B, 0x5B, 0x5D,
                                               0x40, 0x43, 0x78, 0x7B, 0x7E, 0x7F, 0x79 };
    /// The wheel of MIDI moves 64 for each step of the one of MUS
    private static final int WHEEL_STEP = 64;

    private static final String HEADER_TYPE = "vsdk.toolkit.io.music.doom.MusHeader";
    private static final String INSTRUMENTS_TYPE = "int[]";
    private static final String TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";
    private static final String EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

    /// The last velocity of each MIDI channel
    private final int[] velocities;

    /**
    The conversion of one score: the bytes that remain in its lump, its MIDI
    channels, and the track made
    */
    private static class Conversion
    {
        private int remaining;
        private final int[] midiChannels;
        private final MidiTrack track;
        private final ArrayList<Integer> eventIndexes;
        private int tick;
        /// The ticks after the last event read
        private int delay;
        private boolean ended;
        private boolean valid;

        Conversion(int inRemaining)
        {
            remaining = inRemaining;
            midiChannels = new int[CHANNELS];
            for ( int i = 0; i < CHANNELS; i++ ) {
                midiChannels[i] = -1;
            }
            track = new MidiTrack();
            eventIndexes = new ArrayList<Integer>();
            tick = 0;
            delay = 0;
            ended = false;
            valid = true;
        }

        /**
        Whether the lump has the next bytes of the score, which are then taken; without them it is not valid
        */
        boolean take(int bytes)
        {
            if ( remaining < bytes ) {
                valid = false;
                return false;
            }
            remaining -= bytes;
            return true;
        }

        /**
        The channel after the highest one given, but the percussion one
        */
        private int allocateMidiChannel()
        {
            int highest = -1;
            for ( int i = 0; i < CHANNELS; i++ ) {
                highest = Math.max(highest, midiChannels[i]);
            }
            final int channel = highest + 1;
            return channel == GeneralMidi.PERCUSSION_CHANNEL ? channel + 1 : channel;
        }

        /**
        The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
        */
        int getMidiChannel(int musChannel)
        {
            if ( musChannel == MUS_PERCUSSION ) {
                return GeneralMidi.PERCUSSION_CHANNEL;
            }
            if ( midiChannels[musChannel] < 0 ) {
                midiChannels[musChannel] = allocateMidiChannel();
                track.addEvent(MidiEvent.ofController(tick, midiChannels[musChannel],
                    MidiEventController.ALL_NOTES_OFF, 0));
            }
            return midiChannels[musChannel];
        }

        /**
        The event of the lump read now becomes an event of the track
        */
        void addEvent(MidiEvent event)
        {
            eventIndexes.add(track.getEventCount());
            track.addEvent(event);
        }

        /**
        Adds a message of a channel
        */
        void addMessage(MidiEventCommand command, int channel, int first, int second)
        {
            addEvent(MidiEvent.ofChannel(tick, command, channel, first, second));
        }
    }

    public MusPersistence()
    {
        velocities = new int[CHANNELS];
        for ( int i = 0; i < CHANNELS; i++ ) {
            velocities[i] = GeneralMidi.LAST_VALUE;
        }
    }

    /**
    The music of a lump, or null when it is not valid MUS data. Throws IOException
    when the lump can not be read.
    */
    /// OWN (return): new object; the caller holds it.
    public MidiSequence importMus(PersistenceElement in, int length) throws IOException
    {
        /// OWN: used only in this method; released at its end.
        final MusScore score = importScore(in, length);
        return score == null ? null : score.getSequence();
    }

    /**
    The music of a lump with its header, or null when it is not valid MUS data:
    the bytes after what was read of it are then skipped. Throws IOException when
    the lump can not be read.
    */
    /// OWN (return): new object; the caller holds it.
    public MusScore importScore(PersistenceElement in, int length) throws IOException
    {
        if ( length < 0 ) {
            throw new IOException("MusPersistence: negative length");
        }
        if ( length < HEADER_SIZE ) {
            skipTheRest(in, length);
            return null;
        }
        final MusHeader header = importHeader(in, length);
        final int read = HEADER_SIZE + 2 * header.getInstrumentCount();
        if ( header.getScoreStart() < read || header.getScoreStart() >= length ) {
            skipTheRest(in, length - read);
            return null;
        }
        skipTheRest(in, header.getScoreStart() - read);
        final Conversion conversion = new Conversion(length - header.getScoreStart());
        importTrack(in, conversion);
        skipTheRest(in, conversion.remaining);
        if ( !conversion.valid ) {
            return null;
        }
        ArrayList<MidiTrack> tracks = new ArrayList<MidiTrack>();
        tracks.add(conversion.track);
        return new MusScore(header, new MidiSequence(MidiSequence.ONE_TRACK, DIVISION, tracks),
            conversion.eventIndexes);
    }

    private static MusHeader importHeader(PersistenceElement in, int length) throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(HEADER_TYPE, "header");
        try {
            final String id = in.readFixedSizeAsciiString(4);
            final int scoreLength = in.readUInt16LE();
            final int scoreStart = in.readUInt16LE();
            final int primaryChannels = in.readUInt16LE();
            final int secondaryChannels = in.readUInt16LE();
            final int instrumentCount = in.readUInt16LE();
            final int reserved = in.readUInt16LE();
            final ArrayList<Integer> instruments = importInstruments(in,
                Math.min(instrumentCount, (Math.min(scoreStart, length) - HEADER_SIZE) / 2));
            return new MusHeader(scoreLength, scoreStart, primaryChannels, secondaryChannels, instruments);
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    private static ArrayList<Integer> importInstruments(PersistenceElement in, int count) throws IOException
    {
        ArrayList<Integer> instruments = new ArrayList<Integer>();
        if ( count <= 0 ) {
            return instruments;
        }
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(INSTRUMENTS_TYPE, "instruments");
        try {
            for ( int i = 0; i < count; i++ ) {
                final int instrument = in.readUInt16LE();
                instruments.add(instrument);
            }
        }
        finally {
            in.endLabel(labelRef);
        }
        return instruments;
    }

    /**
    The events of the score, up to its end or to one that is not valid
    */
    private void importTrack(PersistenceElement in, Conversion conversion) throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel trackLabelRef = in.startLabel(TRACK_TYPE, "track");
        try {
            while ( conversion.valid && !conversion.ended ) {
                importEvent(in, conversion);
            }
        }
        finally {
            in.endLabel(trackLabelRef);
        }
    }

    /**
    The label of an event says what the event is and what time goes after it; an element that ignores the labels needs
    no text
    */
    /// BORROW: `labelRef`: valid during the call.
    private static void describe(PersistenceLabel labelRef, Conversion conversion)
    {
        if ( labelRef == PersistenceLabel.NONE ) {
            return;
        }
        final MidiTrack track = conversion.track;
        String text = track.getEvent(track.getEventCount() - 1).describe();
        if ( conversion.delay > 0 ) {
            text += ", then " + conversion.delay + " ticks";
        }
        labelRef.setText(text);
    }

    /**
    The next event, with the delay after it when it is the last one of its time
    */
    private void importEvent(PersistenceElement in, Conversion conversion) throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(EVENT_TYPE, "event");
        try {
            conversion.delay = 0;
            if ( !conversion.take(1) ) {
                return;
            }
            final int descriptor = in.readUInt8();
            final int channel = conversion.getMidiChannel(descriptor & CHANNEL_MASK);
            final int kind = descriptor & KIND_MASK;
            if ( kind == SCORE_END ) {
                conversion.addEvent(MidiEvent.ofMeta(conversion.tick, MidiEventMetaType.END_OF_TRACK, new int[0]));
                conversion.ended = true;
            }
            else if ( kind > CHANGE_CONTROLLER ) {
                conversion.valid = false;
                return;
            }
            else if ( !conversion.take(kind == CHANGE_CONTROLLER ? 2 : 1) ) {
                return;
            }
            switch ( kind ) {
              case RELEASE_KEY: {
                final int key = in.readUInt8();
                conversion.addMessage(MidiEventCommand.NOTE_OFF, channel, key & GeneralMidi.LAST_VALUE, 0);
                break;
              }
              case PRESS_KEY: {
                final int key = in.readUInt8();
                if ( (key & MORE) != 0 ) {
                    if ( !conversion.take(1) ) {
                        return;
                    }
                    final int velocity = in.readUInt8();
                    velocities[channel] = velocity & GeneralMidi.LAST_VALUE;
                }
                conversion.addMessage(MidiEventCommand.NOTE_ON, channel, key & GeneralMidi.LAST_VALUE,
                    velocities[channel]);
                break;
              }
              case PITCH_WHEEL: {
                final int wheel = in.readUInt8();
                conversion.addMessage(MidiEventCommand.PITCH_BEND, channel,
                    (wheel * WHEEL_STEP) & GeneralMidi.LAST_VALUE, (wheel * WHEEL_STEP) >> 7);
                break;
              }
              case SYSTEM_EVENT: {
                final int controller = in.readUInt8();
                addSystemMessage(conversion, channel, controller);
                break;
              }
              case CHANGE_CONTROLLER: {
                final int controller = in.readUInt8();
                final int value = in.readUInt8();
                addControllerMessage(conversion, channel, controller, value);
                break;
              }
              default:
                // The end of the score has no data
                break;
            }
            if ( conversion.valid && !conversion.ended && (descriptor & LAST_OF_ITS_TIME) != 0 ) {
                // The ticks up to the next events, 7 bits in each byte from the high ones
                if ( !conversion.take(1) ) {
                    return;
                }
                final int delay = in.readUInt8();
                conversion.delay = delay & GeneralMidi.LAST_VALUE;
                boolean more = (delay & MORE) != 0;
                while ( more ) {
                    if ( !conversion.take(1) ) {
                        return;
                    }
                    final int delayLowBits = in.readUInt8();
                    conversion.delay = (conversion.delay << 7) | (delayLowBits & GeneralMidi.LAST_VALUE);
                    more = (delayLowBits & MORE) != 0;
                }
                conversion.tick += conversion.delay;
            }
            if ( conversion.valid ) {
                describe(labelRef, conversion);
            }
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    private static void addSystemMessage(Conversion conversion, int channel, int controller)
    {
        if ( controller < FIRST_SYSTEM_CONTROLLER || controller > LAST_SYSTEM_CONTROLLER ) {
            conversion.valid = false;
            return;
        }
        conversion.addMessage(MidiEventCommand.CONTROL_CHANGE, channel, CONTROLLERS[controller], 0);
    }

    private static void addControllerMessage(Conversion conversion, int channel, int controller, int value)
    {
        if ( controller > LAST_VALUE_CONTROLLER ) {
            conversion.valid = false;
            return;
        }
        if ( controller == PROGRAM_CONTROLLER ) {
            conversion.addMessage(MidiEventCommand.PROGRAM_CHANGE, channel, value & GeneralMidi.LAST_VALUE, 0);
        }
        else {
            // The values of MUS have 8 bits, but the ones of MIDI have 7
            conversion.addMessage(MidiEventCommand.CONTROL_CHANGE, channel, CONTROLLERS[controller],
                Math.min(value, GeneralMidi.LAST_VALUE));
        }
    }

    private static void skipTheRest(PersistenceElement in, int count) throws IOException
    {
        if ( count > 0 ) {
            in.skip(count);
        }
    }
}
