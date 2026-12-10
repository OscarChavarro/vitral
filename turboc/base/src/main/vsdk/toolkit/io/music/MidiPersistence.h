#ifndef __VSDK_MIDI_PERSISTENCE__
#define __VSDK_MIDI_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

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
    static long readUnsignedShortBE(const DoomLumpBytes &lump, long position);

    static unsigned long readUnsignedIntBE(const DoomLumpBytes &lump, long position);

    static BOOLEAN isChunk(const DoomLumpBytes &lump, long position, const char *type);

    static BOOLEAN check(int status, String *outProblem);

    static BOOLEAN writeChunkHeader(PersistenceElement &out, const char *type, long size, String *outProblem);

  public:
    enum { HEADER_SIZE = 6 };
    enum { CHUNK_HEADER_SIZE = 8 };

    /**
    The music of a file of length bytes, owned by the caller. Throws java::IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when the lump can not be read.

    C++ port note: without exceptions (Turbo C++ 3.0), NULL with the
    message of the IOException of the cpp port in `outProblem`
    */
    static MidiSequence *importMidi(PersistenceElement &in, long length, String *outProblem);
    /**
    Writes the header and one MTrk chunk for each track. Throws java::IOException when it can not write.

    C++ port note: without exceptions (Turbo C++ 3.0), FALSE with the
    message of the IOException of the cpp port in `outProblem`; the bytes
    of a track are written in pieces, as the count of
    PersistenceElement::writeBytes is an int (of 16 bits on Turbo C++ 3.0)
    */
    static BOOLEAN exportMidi(const MidiSequence &sequence, PersistenceElement &out, String *outProblem);
};

#endif
