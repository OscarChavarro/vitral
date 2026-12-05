package vsdk.toolkit.io.geometry;

import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.io.PushbackInputStream;
import java.nio.charset.StandardCharsets;

/**
Stream of little endian 32-bit words of a Need for Speed geometry file.

<p>A chunk starts with a word with its size, maybe followed by fill words
(0x11111111) that align its data; `readChunkSize` skips them.</p>
*/
final class _ReaderBinNeedForSpeedStream
{
    private static final int WORD_SIZE = 4;
    private static final byte FILL = 0x11;

    private final PushbackInputStream input;

    _ReaderBinNeedForSpeedStream(InputStream input)
    {
        this.input = new PushbackInputStream(input, WORD_SIZE);
    }

    boolean hasMore() throws IOException
    {
        return input.available() > 0;
    }

    private byte[] readBytes(int size) throws IOException
    {
        byte[] bytes = input.readNBytes(size);

        if ( bytes.length < size ) {
            throw new EOFException("Need for Speed file ends inside a value");
        }
        return bytes;
    }

    /** An unsigned 32-bit word. */
    long readWord() throws IOException
    {
        byte[] b = readBytes(WORD_SIZE);

        return (b[0] & 0xFFL) | (b[1] & 0xFFL) << 8 | (b[2] & 0xFFL) << 16 |
            (b[3] & 0xFFL) << 24;
    }

    /** An unsigned 16-bit integer. */
    int readShort() throws IOException
    {
        byte[] b = readBytes(2);

        return (b[0] & 0xFF) | (b[1] & 0xFF) << 8;
    }

    float readFloat() throws IOException
    {
        return Float.intBitsToFloat((int)readWord());
    }

    void skipWords(long count) throws IOException
    {
        for ( long i = 0; i < count; i++ ) {
            readWord();
        }
    }

    /**
    Skips the words up to the key, included.
    @return false when the file ends before the key
    */
    boolean skipUntil(long key) throws IOException
    {
        try {
            while ( readWord() != key ) {
            }
            return true;
        }
        catch ( EOFException e ) {
            return false;
        }
    }

    /** The size of the chunk, after which come its data. */
    long readChunkSize() throws IOException
    {
        long size = readWord();
        byte[] word;

        do {
            word = readBytes(WORD_SIZE);
        } while ( word[0] == FILL && word[1] == FILL && word[2] == FILL &&
                  word[3] == FILL );
        input.unread(word);
        return size;
    }

    /**
    A name in a field of the size, padded with zeros, that a separator byte
    follows.
    */
    String readName(int size) throws IOException
    {
        byte[] field = readBytes(size + 1);
        int length = 0;

        while ( length < size && field[length] != 0 ) {
            length++;
        }
        return new String(field, 0, length, StandardCharsets.UTF_8);
    }
}
