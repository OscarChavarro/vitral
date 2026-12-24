#ifndef __VSDK_MIDI_PERSISTENCE__
#define __VSDK_MIDI_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class MidiEvent;
class MidiSequence;
class MidiTrack;
class PersistenceElement;
class _MidiPersistenceChunk;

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

C++ port of Java's `vsdk.toolkit.io.music.MidiPersistence`.
C++ port note: without exceptions (Turbo C++ 3.0), an operation that fails
returns FALSE or NULL, and writes the message of the IOException of the cpp
port in `outProblem`.
*/
class MidiPersistence
{
  public:
    enum { HEADER_SIZE = 6 };
    enum { CHUNK_HEADER_SIZE = 8 };

  private:
    enum { CHUNK_TYPE_SIZE = 4 };
    enum { STATUS_BIT = 0x80 };
    /// The most bytes of one operation of an element, whose count is an int (of 16 bits on Turbo C++ 3.0)
    enum { PIECE = 0x4000 };
    static const char *const SEQUENCE_TYPE;
    static const char *const TRACK_TYPE;
    static const char *const EVENT_TYPE;

    MidiPersistence();

    /**
    Whether the status of an operation of the element is not a failure, which has the IOException of the Java element
    as its problem
    */
    static BOOLEAN check(int status, String *outProblem);

    static MidiSequence *importChunks(PersistenceElement &in, long length, String *outProblem);
    static BOOLEAN importTrack(_MidiPersistenceChunk &chunk, MidiTrack *outTrack, String *outProblem);
    static BOOLEAN importEvents(_MidiPersistenceChunk &chunk, MidiTrack *outTrack, String *outProblem);
    static BOOLEAN importEvent(_MidiPersistenceChunk &chunk, MidiEvent *outEvent, String *outProblem);

    /**
    A number of variable length: 7 bits in each byte, from the high ones, the last one without its high bit
    */
    static BOOLEAN importNumber(_MidiPersistenceChunk &chunk, long *outNumber, String *outProblem);
    static BOOLEAN importBytes(_MidiPersistenceChunk &chunk, ArrayList<int> *outBytes, String *outProblem);

    static ArrayList<unsigned char> headerOf(const MidiSequence &sequence);
    static void putShort(ArrayList<unsigned char> &bytes, long value);
    static BOOLEAN writeChunk(PersistenceElement &out, const char *type, const ArrayList<unsigned char> &bytes);
    static ArrayList<unsigned char> bytesOf(const MidiTrack &track);
    static void putNumber(ArrayList<unsigned char> &bytes, long number);

  public:
    /**
    The music of a file of length bytes, owned by the caller. Throws java::IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when it can not be read.
    */
    static MidiSequence *importMidi(PersistenceElement &in, long length, String *outProblem);

    /**
    Writes the header and one MTrk chunk for each track. Throws java::IOException when it can not write.
    */
    static BOOLEAN exportMidi(const MidiSequence &sequence, PersistenceElement &out, String *outProblem);
};

#endif
