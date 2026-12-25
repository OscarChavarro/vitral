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
    /// BORROW: string constant; never deleted.
    static const char *const SEQUENCE_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const TRACK_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const EVENT_TYPE;

    MidiPersistence();

    /**
    Whether the status of an operation of the element is not a failure, which has the IOException of the Java element
    as its problem
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN check(int status, String *outProblemRef);

    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static MidiSequence *importChunks(PersistenceElement &in, long length, String *outProblemRef);
    /// BORROW: `outTrackRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importTrack(_MidiPersistenceChunk &chunk, MidiTrack *outTrackRef, String *outProblemRef);
    /// BORROW: `outTrackRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importEvents(_MidiPersistenceChunk &chunk, MidiTrack *outTrackRef, String *outProblemRef);
    /// BORROW: `outEventRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importEvent(_MidiPersistenceChunk &chunk, MidiEvent *outEventRef, String *outProblemRef);

    /**
    A number of variable length: 7 bits in each byte, from the high ones, the last one without its high bit
    */
    /// BORROW: `outNumberRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importNumber(_MidiPersistenceChunk &chunk, long *outNumberRef, String *outProblemRef);
    /// BORROW: `outBytesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importBytes(_MidiPersistenceChunk &chunk, ArrayList<int> *outBytesRef, String *outProblemRef);

    static ArrayList<unsigned char> headerOf(const MidiSequence &sequence);
    static void putShort(ArrayList<unsigned char> &bytes, long value);
    /// BORROW: `typeRef`: valid during the call; never deleted here.
    static BOOLEAN writeChunk(PersistenceElement &out, const char *typeRef, const ArrayList<unsigned char> &bytes);
    static ArrayList<unsigned char> bytesOf(const MidiTrack &track);
    static void putNumber(ArrayList<unsigned char> &bytes, long number);

  public:
    /**
    The music of a file of length bytes, owned by the caller. Throws java::IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when it can not be read.
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static MidiSequence *importMidi(PersistenceElement &in, long length, String *outProblemRef);

    /**
    Writes the header and one MTrk chunk for each track. Throws java::IOException when it can not write.
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN exportMidi(const MidiSequence &sequence, PersistenceElement &out, String *outProblemRef);
};

#endif
