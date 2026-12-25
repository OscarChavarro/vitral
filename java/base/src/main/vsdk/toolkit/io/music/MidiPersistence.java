package vsdk.toolkit.io.music;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiEventMetaType;
import vsdk.toolkit.media.music.MidiSequence;
import vsdk.toolkit.media.music.MidiTrack;

/**
Reads and writes Standard MIDI Files: the MThd chunk (its length, format,
number of tracks and division, big endian) and the MTrk chunks, with their
events. The reader skips the chunks of other types, the bytes of a longer
header and what follows the end of a track, and takes the events that do not
repeat the status of the one before (running status); the writer always
writes it. As the games of the period, the reader takes a track whose length
does not match its bytes: a length past the end of the file ends at the end of
the file, and an event that crosses the length takes its bytes from after it,
and then the track goes on up to its end event. Each event is read inside a label named event, whose text says
what it is.
*/
public final class MidiPersistence
{
    public static final int HEADER_SIZE = 6;
    public static final int CHUNK_HEADER_SIZE = 8;

    private static final int CHUNK_TYPE_SIZE = 4;
    private static final int STATUS_BIT = 0x80;
    private static final String SEQUENCE_TYPE = "vsdk.toolkit.media.music.MidiSequence";
    private static final String TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";
    private static final String EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

    /**
    The reading of the bytes of one MTrk chunk
    */
    private static class Chunk
    {
        private final PersistenceElement source;
        /// Bytes up to the length of the chunk, or up to the end of the file if it is shorter
        private long remaining;
        /// Bytes of the file after the length of the chunk
        private long beyond;
        /// An event took bytes from after the length: the length is wrong, and the events say where the track ends
        private boolean crossed;
        private int tick;
        /// The status of the last message of a channel, or 0
        private int runningStatus;

        Chunk(PersistenceElement inElement, long size, long available)
        {
            source = inElement;
            remaining = Math.min(size, available);
            beyond = size < available ? available - size : 0;
            crossed = false;
            tick = 0;
            runningStatus = 0;
        }

        boolean hasMore()
        {
            return remaining > 0 || (crossed && beyond > 0);
        }

        /**
        Counts the bytes read, from after the length when it is passed
        */
        void consume(long count)
        {
            if ( count > remaining ) {
                crossed = true;
                beyond -= count - remaining;
                remaining = 0;
            }
            else {
                remaining -= count;
            }
        }

        int readByte() throws IOException
        {
            if ( remaining + beyond <= 0 ) {
                throw new IOException("MidiPersistence: a track ends inside an event");
            }
            consume(1);
            return source.readUInt8();
        }
    }

    private MidiPersistence()
    {
    }

    /**
    The music of a file of length bytes. Throws IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when it can not be read.
    */
    /// OWN (return): new object; the caller holds it.
    public static MidiSequence importMidi(PersistenceElement in, int length) throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(SEQUENCE_TYPE, "sequence");
        try {
            return importChunks(in, length);
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller holds it.
    private static MidiSequence importChunks(PersistenceElement in, int length) throws IOException
    {
        if ( length < CHUNK_HEADER_SIZE + HEADER_SIZE ) {
            throw new IOException("MidiPersistence: not a Standard MIDI File");
        }
        final String headerType = in.readFixedSizeAsciiString(CHUNK_TYPE_SIZE);
        if ( !headerType.equals("MThd") ) {
            throw new IOException("MidiPersistence: not a Standard MIDI File");
        }
        final long headerSize = in.readUInt32BE();
        if ( headerSize < HEADER_SIZE || headerSize > length - CHUNK_HEADER_SIZE ) {
            throw new IOException("MidiPersistence: the header goes past the end of the file");
        }
        final int format = in.readUInt16BE();
        final int trackCount = in.readUInt16BE();
        final int division = in.readUInt16BE();
        if ( headerSize > HEADER_SIZE ) {
            in.skip(headerSize - HEADER_SIZE);
        }
        ArrayList<MidiTrack> tracks = new ArrayList<MidiTrack>();
        long remaining = length - CHUNK_HEADER_SIZE - headerSize;
        while ( tracks.size() < trackCount && remaining >= CHUNK_HEADER_SIZE ) {
            final String chunkType = in.readFixedSizeAsciiString(CHUNK_TYPE_SIZE);
            final long size = in.readUInt32BE();
            remaining -= CHUNK_HEADER_SIZE;
            if ( chunkType.equals("MTrk") ) {
                final Chunk chunk = new Chunk(in, size, remaining);
                tracks.add(importTrack(chunk));
                remaining = chunk.beyond;
                continue;
            }
            if ( size > remaining ) {
                throw new IOException("MidiPersistence: a chunk goes past the end of the file");
            }
            if ( size > 0 ) {
                in.skip(size);
            }
            remaining -= size;
        }
        return new MidiSequence(format, division, tracks);
    }

    private static MidiTrack importTrack(Chunk chunk) throws IOException
    {
        final MidiTrack track = new MidiTrack();
        final PersistenceElement in = chunk.source;
        boolean ended = false;
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel trackLabelRef = in.startLabel(TRACK_TYPE, "track");
        try {
            while ( chunk.hasMore() && !ended ) {
                /// BORROW: label of the persistence element; valid until `endLabel`, which releases
                /// it.
                PersistenceLabel labelRef = in.startLabel(EVENT_TYPE, "event");
                try {
                    final MidiEvent event = importEvent(chunk);
                    track.addEvent(event);
                    ended = event.getMetaType() == MidiEventMetaType.END_OF_TRACK;
                    if ( labelRef != PersistenceLabel.NONE ) {
                        labelRef.setText(event.describe());
                    }
                }
                finally {
                    in.endLabel(labelRef);
                }
            }
            if ( chunk.remaining > 0 ) {
                in.skip(chunk.remaining);
                chunk.remaining = 0;
            }
        }
        finally {
            in.endLabel(trackLabelRef);
        }
        return track;
    }

    private static MidiEvent importEvent(Chunk chunk) throws IOException
    {
        chunk.tick += importNumber(chunk);
        final int status = chunk.readByte();
        final MidiEventCommand statusCommand = MidiEventCommand.ofStatus(status);
        if ( statusCommand == MidiEventCommand.META ) {
            final int metaType = chunk.readByte();
            return MidiEvent.ofMetaNumber(chunk.tick, metaType, importBytes(chunk));
        }
        if ( statusCommand == MidiEventCommand.SYSTEM_EXCLUSIVE ||
             statusCommand == MidiEventCommand.SYSTEM_EXCLUSIVE_REST ) {
            chunk.runningStatus = 0;
            return MidiEvent.ofSystemExclusive(chunk.tick, statusCommand, importBytes(chunk));
        }
        if ( status >= MidiEventCommand.SYSTEM_EXCLUSIVE.getStatus() ) {
            throw new IOException("MidiPersistence: an event that a file does not have");
        }
        final boolean repeated = status < STATUS_BIT;
        if ( repeated && chunk.runningStatus == 0 ) {
            throw new IOException("MidiPersistence: a track with data without an event");
        }
        if ( !repeated ) {
            chunk.runningStatus = status;
        }
        // Without a status of its own, the byte read is already the first number
        final MidiEventCommand command = MidiEventCommand.ofStatus(chunk.runningStatus);
        final int channel = chunk.runningStatus & 0x0F;
        final int first = repeated ? status : chunk.readByte();
        int second = 0;
        if ( command.getNumberCount() > 1 ) {
            second = chunk.readByte();
        }
        return MidiEvent.ofChannel(chunk.tick, command, channel, first & GeneralMidi.LAST_VALUE,
            second & GeneralMidi.LAST_VALUE);
    }

    /**
    A number of variable length: 7 bits in each byte, from the high ones, the last one without its high bit
    */
    private static int importNumber(Chunk chunk) throws IOException
    {
        int number = 0;
        boolean more = true;
        while ( more ) {
            final int digit = chunk.readByte();
            number = (number << 7) | (digit & 0x7F);
            more = (digit & 0x80) != 0;
        }
        return number;
    }

    private static int[] importBytes(Chunk chunk) throws IOException
    {
        final int size = importNumber(chunk);
        if ( size < 0 || size > chunk.remaining + chunk.beyond ) {
            throw new IOException("MidiPersistence: an event goes past the end of its track");
        }
        /// OWN: used only in this method; released at its end.
        final byte[] bytes = new byte[size];
        if ( size > 0 ) {
            chunk.source.readBytes(bytes, 0, size);
        }
        chunk.consume(size);
        final int[] values = new int[size];
        for ( int i = 0; i < size; i++ ) {
            values[i] = bytes[i] & 0xFF;
        }
        return values;
    }

    /**
    Writes the header and one MTrk chunk for each track. Throws IOException when it can not write.
    */
    public static void exportMidi(MidiSequence sequence, PersistenceElement out) throws IOException
    {
        /// BORROW: label owned by the persistence element `out`; valid until its `endLabel`.
        PersistenceLabel labelRef = out.startLabel(SEQUENCE_TYPE, "sequence");
        try {
            writeChunk(out, "MThd", headerOf(sequence));
            for ( int i = 0; i < sequence.getTrackCount(); i++ ) {
                writeChunk(out, "MTrk", bytesOf(sequence.getTrack(i)));
            }
        }
        catch ( IOException e ) {
            throw new IOException("MidiPersistence: can not write the MIDI file", e);
        }
        finally {
            out.endLabel(labelRef);
        }
    }

    private static ArrayList<Integer> headerOf(MidiSequence sequence)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        putShort(bytes, sequence.getFormat());
        putShort(bytes, sequence.getTrackCount());
        putShort(bytes, sequence.getDivision());
        return bytes;
    }

    private static void putShort(ArrayList<Integer> bytes, int value)
    {
        bytes.add((value >> 8) & 0xFF);
        bytes.add(value & 0xFF);
    }

    private static void writeChunk(PersistenceElement out, String type, ArrayList<Integer> bytes) throws IOException
    {
        /// OWN: used only in this method; released at its end.
        final byte[] chunk = new byte[CHUNK_TYPE_SIZE + bytes.size()];
        for ( int i = 0; i < CHUNK_TYPE_SIZE; i++ ) {
            chunk[i] = (byte)type.charAt(i);
        }
        for ( int i = 0; i < bytes.size(); i++ ) {
            chunk[CHUNK_TYPE_SIZE + i] = (byte)(int)bytes.get(i);
        }
        out.writeBytes(chunk, 0, CHUNK_TYPE_SIZE);
        out.writeInt32BE(bytes.size());
        if ( bytes.size() > 0 ) {
            out.writeBytes(chunk, CHUNK_TYPE_SIZE, bytes.size());
        }
    }

    private static ArrayList<Integer> bytesOf(MidiTrack track)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        int tick = 0;
        for ( int i = 0; i < track.getEventCount(); i++ ) {
            final MidiEvent event = track.getEvent(i);
            putNumber(bytes, event.getTick() - tick);
            tick = event.getTick();
            bytes.add(event.getStatus());
            if ( event.getCommand() == MidiEventCommand.META ) {
                bytes.add(event.getMetaNumber());
            }
            if ( !event.isOfChannel() ) {
                putNumber(bytes, event.getDataCount());
            }
            for ( int k = 0; k < event.getDataCount(); k++ ) {
                bytes.add(event.getData(k));
            }
        }
        return bytes;
    }

    private static void putNumber(ArrayList<Integer> bytes, int number)
    {
        int shift = 0;
        while ( shift < 28 && (number >> (shift + 7)) != 0 ) {
            shift += 7;
        }
        for ( ; shift > 0; shift -= 7 ) {
            bytes.add(((number >> shift) & 0x7F) | 0x80);
        }
        bytes.add(number & 0x7F);
    }
}
