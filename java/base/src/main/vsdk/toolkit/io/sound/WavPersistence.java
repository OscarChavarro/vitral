package vsdk.toolkit.io.sound;

import java.io.IOException;
import java.nio.charset.StandardCharsets;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.sound.PcmSound;

/**
Reads and writes the wave files (WAV) of linear PCM samples: a RIFF file of
form WAVE, with a `fmt ` chunk (the format, 1 for PCM, the channels, the
sample rate, the bytes per second, the bytes of a frame and the bits of a
sample) and a `data` chunk with the samples. Every number is little endian,
and a chunk of an odd size is followed by a byte of padding.

The reader reads the fields one by one inside a label named wave, each chunk
inside a label named chunk, and skips the chunks it does not know (`LIST`,
`fact`...), the bytes of a `fmt ` chunk after its 16 bytes, and the bytes
after the RIFF file.
*/
public final class WavPersistence
{
    public static final int PCM = 1;
    /// The bytes of a `fmt ` chunk of PCM
    public static final int FORMAT_SIZE = 16;
    /// The bytes of the RIFF header, and of the header of a chunk
    public static final int RIFF_HEADER_SIZE = 12;
    public static final int CHUNK_HEADER_SIZE = 8;

    private static final String RIFF = "RIFF";
    private static final String WAVE = "WAVE";
    private static final String FORMAT = "fmt ";
    private static final String DATA = "data";
    private static final String SOUND_TYPE = "vsdk.toolkit.media.sound.PcmSound";
    private static final String CHUNK_TYPE = "riffChunk";
    private static final String BYTES_TYPE = "byte[]";

    private WavPersistence()
    {
    }

    /**
    Writes the sound as a wave file of PCM samples
    */
    public static void exportWav(PersistenceElement out, PcmSound sound) throws IOException
    {
        final byte[] data = sound.getData();
        final int padding = data.length % 2;
        final int blockAlign = sound.getChannels() * ((sound.getBitsPerSample() + 7) / 8);
        writeTag(out, RIFF);
        out.writeInt32LE(4 + CHUNK_HEADER_SIZE + FORMAT_SIZE + CHUNK_HEADER_SIZE + data.length + padding);
        writeTag(out, WAVE);
        writeTag(out, FORMAT);
        out.writeInt32LE(FORMAT_SIZE);
        out.writeInt16LE(PCM);
        out.writeInt16LE(sound.getChannels());
        out.writeInt32LE(sound.getSampleRate());
        out.writeInt32LE(sound.getSampleRate() * blockAlign);
        out.writeInt16LE(blockAlign);
        out.writeInt16LE(sound.getBitsPerSample());
        writeTag(out, DATA);
        out.writeInt32LE(data.length);
        out.writeBytes(data, 0, data.length);
        if ( padding > 0 ) {
            out.writeInt8(0);
        }
    }

    private static void writeTag(PersistenceElement out, String tag) throws IOException
    {
        final byte[] bytes = tag.getBytes(StandardCharsets.ISO_8859_1);
        out.writeBytes(bytes, 0, bytes.length);
    }

    /**
    The sound of the next length bytes, or null when its samples are not
    linear PCM. Throws IOException when they are not a RIFF file of form
    WAVE, a chunk goes past their end, or they have no `fmt ` or no `data`
    chunk.
    */
    /// OWN (return): new object; the caller holds it.
    public static PcmSound importWav(PersistenceElement in, int length) throws IOException
    {
        if ( length < RIFF_HEADER_SIZE ) {
            throw new IOException("WavPersistence: no RIFF header");
        }
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(SOUND_TYPE, "wave");
        try {
            return importFields(in, length);
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller holds it.
    private static PcmSound importFields(PersistenceElement in, int length) throws IOException
    {
        final String riff = in.readFixedSizeAsciiString(4);
        final long riffSize = in.readUInt32LE();
        final String wave = in.readFixedSizeAsciiString(4);
        if ( !riff.equals(RIFF) || !wave.equals(WAVE) ) {
            throw new IOException("WavPersistence: not a RIFF file of form WAVE");
        }
        final long end = Math.max(RIFF_HEADER_SIZE, Math.min(length, CHUNK_HEADER_SIZE + riffSize));
        long remaining = end - RIFF_HEADER_SIZE;
        WavFormat format = null;
        byte[] samples = null;
        while ( remaining >= CHUNK_HEADER_SIZE ) {
            /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
            PersistenceLabel chunkLabelRef = in.startLabel(CHUNK_TYPE, "chunk");
            try {
                final String chunkId = in.readFixedSizeAsciiString(4);
                final long chunkSize = in.readUInt32LE();
                remaining -= CHUNK_HEADER_SIZE;
                if ( chunkSize > remaining ) {
                    throw new IOException("WavPersistence: the chunk " + chunkId + " goes past the end");
                }
                if ( chunkId.equals(FORMAT) ) {
                    format = importFormat(in, chunkSize);
                }
                else if ( chunkId.equals(DATA) ) {
                    samples = importSamples(in, (int)chunkSize);
                }
                else {
                    in.skip(chunkSize);
                }
                remaining -= chunkSize;
                if ( chunkSize % 2 != 0 && remaining > 0 ) {
                    in.skip(1);
                    remaining--;
                }
            }
            finally {
                in.endLabel(chunkLabelRef);
            }
        }
        skipTheRest(in, length - (end - remaining));
        if ( format == null || samples == null ) {
            throw new IOException("WavPersistence: no fmt or no data chunk");
        }
        if ( format.code != PCM ) {
            return null;
        }
        return new PcmSound(format.sampleRate, format.channels, format.bitsPerSample, samples);
    }

    /**
    The fields of a `fmt ` chunk of chunkSize bytes
    */
    private static WavFormat importFormat(PersistenceElement in, long chunkSize) throws IOException
    {
        if ( chunkSize < FORMAT_SIZE ) {
            throw new IOException("WavPersistence: a fmt chunk of " + chunkSize + " bytes");
        }
        final int formatCode = in.readUInt16LE();
        final int channels = in.readUInt16LE();
        final long sampleRate = in.readUInt32LE();
        final long byteRate = in.readUInt32LE();
        final int blockAlign = in.readUInt16LE();
        final int bitsPerSample = in.readUInt16LE();
        skipTheRest(in, chunkSize - FORMAT_SIZE);
        return new WavFormat(formatCode, channels, (int)sampleRate, (int)byteRate, blockAlign, bitsPerSample);
    }

    private static byte[] importSamples(PersistenceElement in, int count) throws IOException
    {
        final byte[] samples = new byte[count];
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(BYTES_TYPE, "samples");
        try {
            in.readBytes(samples, 0, count);
        }
        finally {
            in.endLabel(labelRef);
        }
        return samples;
    }

    private static void skipTheRest(PersistenceElement in, long count) throws IOException
    {
        if ( count > 0 ) {
            in.skip(count);
        }
    }

    /**
    The fields of a `fmt ` chunk
    */
    private static final class WavFormat
    {
        private final int code;
        private final int channels;
        private final int sampleRate;
        private final int byteRate;
        private final int blockAlign;
        private final int bitsPerSample;

        private WavFormat(int inCode, int inChannels, int inSampleRate, int inByteRate, int inBlockAlign,
                          int inBitsPerSample)
        {
            code = inCode;
            channels = inChannels;
            sampleRate = inSampleRate;
            byteRate = inByteRate;
            blockAlign = inBlockAlign;
            bitsPerSample = inBitsPerSample;
        }
    }
}
