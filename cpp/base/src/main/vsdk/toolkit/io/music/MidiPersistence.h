#ifndef __VSDK_MIDI_PERSISTENCE__
#define __VSDK_MIDI_PERSISTENCE__

class DoomLumpBytes;
class MidiSequence;
class PersistenceElement;

/**
Reads and writes Standard MIDI Files: the MThd chunk (its length, format,
number of tracks and division, big endian) and the MTrk chunks. The reader
skips the chunks of other types and the bytes of a longer header.
*/
class MidiPersistence
{
  private:
    static int readUnsignedShortBE(const DoomLumpBytes &lump, int position);

    static unsigned int readUnsignedIntBE(const DoomLumpBytes &lump, int position);

    static bool isChunk(const DoomLumpBytes &lump, int position, const char *type);

    static void check(int status);

    static void writeChunkHeader(PersistenceElement &out, const char *type, int size);

  public:
    static constexpr int HEADER_SIZE = 6;
    static constexpr int CHUNK_HEADER_SIZE = 8;

    /**
    The music of a file of length bytes, owned by the caller. Throws java::IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when the lump can not be read.
    */
    static MidiSequence *importMidi(PersistenceElement &in, int length);
    /**
    Writes the header and one MTrk chunk for each track. Throws java::IOException when it can not write.
    */
    static void exportMidi(const MidiSequence &sequence, PersistenceElement &out);
};

#endif
