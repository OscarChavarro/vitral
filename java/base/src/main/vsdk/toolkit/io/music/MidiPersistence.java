package vsdk.toolkit.io.music;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.music.MidiSequence;

/**
Reads and writes Standard MIDI Files: the MThd chunk (its length, format,
number of tracks and division, big endian) and the MTrk chunks. The reader
skips the chunks of other types and the bytes of a longer header.
*/
public final class MidiPersistence
{
    public static final int HEADER_SIZE = 6;
    public static final int CHUNK_HEADER_SIZE = 8;

    /**
    A write of the element that fails with an IOException
    */
    private interface Operation
    {
        void run() throws IOException;
    }

    private MidiPersistence()
    {
    }

    private static int readUnsignedShortBE(DoomLumpBytes lump, int position) throws IOException
    {
        return (lump.readUnsignedByte(position) << 8) | lump.readUnsignedByte(position + 1);
    }

    /**
    An unsigned 32 bits number, kept in a long
    */
    private static long readUnsignedIntBE(DoomLumpBytes lump, int position) throws IOException
    {
        return ((long)readUnsignedShortBE(lump, position) << 16) | (long)readUnsignedShortBE(lump, position + 2);
    }

    private static boolean isChunk(DoomLumpBytes lump, int position, String type) throws IOException
    {
        for ( int i = 0; i < 4; i++ ) {
            if ( lump.readUnsignedByte(position + i) != (type.charAt(i) & 0xFF) ) {
                return false;
            }
        }
        return true;
    }

    private static void check(Operation operation) throws IOException
    {
        try {
            operation.run();
        }
        catch ( IOException e ) {
            throw new IOException("MidiPersistence: can not write the MIDI file", e);
        }
    }

    private static void writeChunkHeader(PersistenceElement out, String type, int size) throws IOException
    {
        final byte[] bytes = type.getBytes(StandardCharsets.ISO_8859_1);
        check(() -> out.writeBytes(bytes, 0, 4));
        check(() -> out.writeInt32BE(size));
    }

    /**
    The music of a file of length bytes. Throws IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when the lump can not be read.
    */
    public static MidiSequence importMidi(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "MidiPersistence",
            "vsdk.toolkit.media.music.MidiSequence", "sequence");
        if ( lump.size() < CHUNK_HEADER_SIZE + HEADER_SIZE || !isChunk(lump, 0, "MThd") ) {
            lump.fail("not a Standard MIDI File");
        }
        final long headerSize = readUnsignedIntBE(lump, 4);
        if ( headerSize < HEADER_SIZE || headerSize > ((long)(lump.size() - CHUNK_HEADER_SIZE) & 0xFFFFFFFFL) ) {
            lump.fail("the header goes past the end of the file");
        }
        final int format = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE);
        final int trackCount = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE + 2);
        final int division = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE + 4);
        ArrayList<ArrayList<Integer>> tracks = new ArrayList<ArrayList<Integer>>();
        int position = CHUNK_HEADER_SIZE + (int)headerSize;
        while ( tracks.size() < trackCount && position + CHUNK_HEADER_SIZE <= lump.size() ) {
            final long size = readUnsignedIntBE(lump, position + 4);
            if ( size > ((long)(lump.size() - position - CHUNK_HEADER_SIZE) & 0xFFFFFFFFL) ) {
                lump.fail("a chunk goes past the end of the file");
            }
            if ( isChunk(lump, position, "MTrk") ) {
                ArrayList<Integer> track = new ArrayList<Integer>();
                for ( int i = 0; i < (int)size; i++ ) {
                    track.add(lump.readUnsignedByte(position + CHUNK_HEADER_SIZE + i));
                }
                tracks.add(track);
            }
            position += CHUNK_HEADER_SIZE + (int)size;
        }
        return new MidiSequence(format, division, tracks);
    }

    /**
    Writes the header and one MTrk chunk for each track. Throws IOException when it can not write.
    */
    public static void exportMidi(MidiSequence sequence, PersistenceElement out) throws IOException
    {
        PersistenceLabel label = out.startLabel("vsdk.toolkit.media.music.MidiSequence", "sequence");
        writeChunkHeader(out, "MThd", HEADER_SIZE);
        check(() -> out.writeInt16BE(sequence.getFormat()));
        check(() -> out.writeInt16BE(sequence.getTrackCount()));
        check(() -> out.writeInt16BE(sequence.getDivision()));
        for ( int i = 0; i < sequence.getTrackCount(); i++ ) {
            final ArrayList<Integer> track = sequence.getTrack(i);
            writeChunkHeader(out, "MTrk", track.size());
            if ( track.size() > 0 ) {
                final byte[] bytes = new byte[track.size()];
                for ( int k = 0; k < bytes.length; k++ ) {
                    bytes[k] = (byte)(int)track.get(k);
                }
                check(() -> out.writeBytes(bytes, 0, bytes.length));
            }
        }
        out.endLabel(label);
    }
}
