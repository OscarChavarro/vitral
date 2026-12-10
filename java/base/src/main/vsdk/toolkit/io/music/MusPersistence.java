package vsdk.toolkit.io.music;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.music.MidiSequence;

/**
Reads the music of the DMX sound library of the Doom engine (MUS: a header
with the start of the score, and events of 16 channels, the last one for the
percussion) as a MIDI sequence of one track, as the mus2mid of Chocolate Doom
converts it: 70 ticks per quarter note, the MUS channels on the first free
MIDI channels (but the percussion on channel 9), an "all notes off" at the
first use of a channel, and the controller values over 127 made 127.

As that converter, a reader keeps the last velocity of each MIDI channel and
the delay not written yet from one score to the next: the velocities of a
score that does not give them are the ones of the scores read before.
*/
public class MusPersistence
{
    private static final int HEADER_SIZE = 14;
    // The events of MUS
    private static final int RELEASE_KEY = 0x00;
    private static final int PRESS_KEY = 0x10;
    private static final int PITCH_WHEEL = 0x20;
    private static final int SYSTEM_EVENT = 0x30;
    private static final int CHANGE_CONTROLLER = 0x40;
    private static final int SCORE_END = 0x60;
    // The events of MIDI
    private static final int MIDI_RELEASE_KEY = 0x80;
    private static final int MIDI_PRESS_KEY = 0x90;
    private static final int MIDI_CHANGE_CONTROLLER = 0xB0;
    private static final int MIDI_CHANGE_PATCH = 0xC0;
    private static final int MIDI_PITCH_WHEEL = 0xE0;
    private static final int ALL_NOTES_OFF = 0x7B;
    // The MIDI controllers of the MUS controllers
    private static final int[] CONTROLLERS = { 0x00, 0x20, 0x01, 0x07, 0x0A, 0x0B, 0x5B, 0x5D,
                                               0x40, 0x43, 0x78, 0x7B, 0x7E, 0x7F, 0x79 };

    public static final int CHANNELS = 16;
    public static final int DIVISION = 70;
    public static final int MUS_PERCUSSION = 15;
    public static final int MIDI_PERCUSSION = 9;

    // Bytes, from 0 to 127
    private final int[] velocities;
    // An unsigned 32 bits number
    private int queuedTime;

    /**
    The reading of one score: its bytes, where it goes, its MIDI channels and the track made
    */
    private static class Conversion
    {
        private final MusPersistence reader;
        private final DoomLumpBytes lump;
        private int position;
        private final int[] channelMap;
        private final ArrayList<Integer> track;

        Conversion(MusPersistence inReader, DoomLumpBytes inLump, int start)
        {
            reader = inReader;
            lump = inLump;
            position = start;
            channelMap = new int[CHANNELS];
            track = new ArrayList<Integer>();
            for ( int i = 0; i < CHANNELS; i++ ) {
                channelMap[i] = -1;
            }
        }

        /**
        A byte of the score in value[0]; false at its end
        */
        boolean getByte(int[] value) throws IOException
        {
            if ( position >= lump.size() ) {
                return false;
            }
            value[0] = lump.readUnsignedByte(position++);
            return true;
        }

        private void put(int value)
        {
            track.add(value & 0xFF);
        }

        /**
        The delay as a number of variable length, from its high 7 bits
        */
        private void writeTime()
        {
            int time = reader.queuedTime;
            int buffer = time & 0x7F;
            while ( (time >>>= 7) != 0 ) {
                buffer <<= 8;
                buffer |= ((time & 0x7F) | 0x80);
            }
            for ( ;; ) {
                put(buffer & 0xFF);
                if ( (buffer & 0x80) == 0 ) {
                    break;
                }
                buffer >>>= 8;
            }
            reader.queuedTime = 0;
        }

        private void writeEvent(int status, int first)
        {
            writeTime();
            put(status);
            put(first);
        }

        private void writeEvent(int status, int first, int second)
        {
            writeEvent(status, first);
            put(second);
        }

        void writePressKey(int channel, int key, int velocity)
        {
            writeEvent(MIDI_PRESS_KEY | channel, key & 0x7F, velocity & 0x7F);
        }

        void writeReleaseKey(int channel, int key)
        {
            writeEvent(MIDI_RELEASE_KEY | channel, key & 0x7F, 0);
        }

        void writePitchWheel(int channel, int wheel)
        {
            writeEvent(MIDI_PITCH_WHEEL | channel, wheel & 0x7F, (wheel >> 7) & 0x7F);
        }

        void writeChangePatch(int channel, int patch)
        {
            writeEvent(MIDI_CHANGE_PATCH | channel, patch & 0x7F);
        }

        /**
        The values of MUS have 8 bits, but MIDI ones have 7
        */
        private void writeController(int channel, int control, int value)
        {
            writeEvent(MIDI_CHANGE_CONTROLLER | channel, control & 0x7F, (value & 0x80) != 0 ? 0x7F : value);
        }

        void writeChangeController(int channel, int control, int value)
        {
            writeController(channel, control, value);
        }

        void writeEndTrack()
        {
            writeTime();
            put(0xFF);
            put(0x2F);
            put(0x00);
        }

        /**
        The channel after the highest one given, but the percussion one
        */
        private int allocateMidiChannel()
        {
            int highest = -1;
            for ( int i = 0; i < CHANNELS; i++ ) {
                highest = channelMap[i] > highest ? channelMap[i] : highest;
            }
            final int channel = highest + 1;
            return channel == MIDI_PERCUSSION ? channel + 1 : channel;
        }

        /**
        The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
        */
        int getMidiChannel(int musChannel)
        {
            if ( musChannel == MUS_PERCUSSION ) {
                return MIDI_PERCUSSION;
            }
            if ( channelMap[musChannel] == -1 ) {
                channelMap[musChannel] = allocateMidiChannel();
                writeController(channelMap[musChannel], ALL_NOTES_OFF, 0);
            }
            return channelMap[musChannel];
        }

        ArrayList<Integer> getTrack()
        {
            return track;
        }
    }

    public MusPersistence()
    {
        velocities = new int[CHANNELS];
        queuedTime = 0;
        for ( int i = 0; i < CHANNELS; i++ ) {
            velocities[i] = 127;
        }
    }

    /**
    Reads the events of the score; false when they are not valid
    */
    private boolean convert(Conversion conversion) throws IOException
    {
        boolean scoreEnd = false;
        while ( !scoreEnd ) {
            // A block of events, up to the one with its high bit set
            for ( ;; ) {
                int[] descriptor = { 0 };
                if ( !conversion.getByte(descriptor) ) {
                    return false;
                }
                final int channel = conversion.getMidiChannel(descriptor[0] & 0x0F);
                int[] first = { 0 };
                int[] second = { 0 };
                switch ( descriptor[0] & 0x70 ) {
                  case RELEASE_KEY:
                    if ( !conversion.getByte(first) ) {
                        return false;
                    }
                    conversion.writeReleaseKey(channel, first[0]);
                    break;
                  case PRESS_KEY:
                    if ( !conversion.getByte(first) ) {
                        return false;
                    }
                    if ( (first[0] & 0x80) != 0 ) {
                        if ( !conversion.getByte(second) ) {
                            return false;
                        }
                        velocities[channel] = second[0] & 0x7F;
                    }
                    conversion.writePressKey(channel, first[0], velocities[channel]);
                    break;
                  case PITCH_WHEEL:
                    // A pitch wheel at the end of the score is not written
                    if ( conversion.getByte(first) ) {
                        conversion.writePitchWheel(channel, first[0] * 64);
                    }
                    break;
                  case SYSTEM_EVENT:
                    if ( !conversion.getByte(first) || first[0] < 10 || first[0] > 14 ) {
                        return false;
                    }
                    conversion.writeChangeController(channel, CONTROLLERS[first[0]], 0);
                    break;
                  case CHANGE_CONTROLLER:
                    if ( !conversion.getByte(first) || !conversion.getByte(second) ) {
                        return false;
                    }
                    if ( first[0] == 0 ) {
                        conversion.writeChangePatch(channel, second[0]);
                    }
                    else if ( first[0] > 9 ) {
                        return false;
                    }
                    else {
                        conversion.writeChangeController(channel, CONTROLLERS[first[0]], second[0]);
                    }
                    break;
                  case SCORE_END:
                    scoreEnd = true;
                    break;
                  default:
                    return false;
                }
                if ( (descriptor[0] & 0x80) != 0 ) {
                    break;
                }
                if ( scoreEnd ) {
                    break;
                }
            }
            // The delay after the block
            if ( !scoreEnd ) {
                int delay = 0;
                int[] value = { 0x80 };
                while ( (value[0] & 0x80) != 0 ) {
                    if ( !conversion.getByte(value) ) {
                        return false;
                    }
                    delay = delay * 128 + (value[0] & 0x7F);
                }
                queuedTime += delay;
            }
        }
        conversion.writeEndTrack();
        return true;
    }

    /**
    The music of a lump, or null when it is not valid MUS data. Throws IOException
    when the lump can not be read.
    */
    public MidiSequence importMus(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "MusPersistence",
            "vsdk.toolkit.media.music.MidiSequence", "sequence");
        if ( lump.size() < HEADER_SIZE ) {
            return null;
        }
        final int scoreStart = lump.readUnsignedByte(6) | (lump.readUnsignedByte(7) << 8);
        if ( scoreStart >= lump.size() ) {
            return null;
        }
        Conversion conversion = new Conversion(this, lump, scoreStart);
        if ( !convert(conversion) ) {
            return null;
        }
        ArrayList<ArrayList<Integer>> tracks = new ArrayList<ArrayList<Integer>>();
        tracks.add(conversion.getTrack());
        return new MidiSequence(MidiSequence.ONE_TRACK, DIVISION, tracks);
    }
}
