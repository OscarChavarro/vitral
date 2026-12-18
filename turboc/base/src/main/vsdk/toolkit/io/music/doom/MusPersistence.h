#ifndef __VSDK_MUS_PERSISTENCE__
#define __VSDK_MUS_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class MidiSequence;
class MusHeader;
class MusScore;
class PersistenceElement;
class PersistenceLabel;
class _MusPersistenceConversion;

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

C++ port of Java's `vsdk.toolkit.io.music.doom.MusPersistence`.
C++ port note: without exceptions (Turbo C++ 3.0), an operation that fails
returns FALSE or NULL, and writes the message of the IOException of the cpp
port in `outProblem`, which stays as it was when the lump is only not valid.
*/
class MusPersistence
{
  public:
    enum { HEADER_SIZE = 16 };
    enum { CHANNELS = 16 };
    enum { DIVISION = 70 };
    enum { MUS_PERCUSSION = 15 };

  private:
    // The parts of the descriptor of an event
    enum { LAST_OF_ITS_TIME = 0x80 };
    enum { KIND_MASK = 0x70 };
    enum { CHANNEL_MASK = 0x0F };
    // The kinds of events of MUS
    enum { RELEASE_KEY = 0x00 };
    enum { PRESS_KEY = 0x10 };
    enum { PITCH_WHEEL = 0x20 };
    enum { SYSTEM_EVENT = 0x30 };
    enum { CHANGE_CONTROLLER = 0x40 };
    enum { SCORE_END = 0x60 };
    /// The bit of a key that says that its velocity follows, and of a delay that has more bytes
    enum { MORE = 0x80 };
    // The controllers of MUS: the first one is the program, the next ones have a value, and the last ones do not
    enum { PROGRAM_CONTROLLER = 0 };
    enum { LAST_VALUE_CONTROLLER = 9 };
    enum { FIRST_SYSTEM_CONTROLLER = 10 };
    enum { LAST_SYSTEM_CONTROLLER = 14 };
    // The MIDI controllers of the MUS ones
    static const int CONTROLLERS[15];
    /// The wheel of MIDI moves 64 for each step of the one of MUS
    enum { WHEEL_STEP = 64 };

    static const char *const HEADER_TYPE;
    static const char *const INSTRUMENTS_TYPE;
    static const char *const TRACK_TYPE;
    static const char *const EVENT_TYPE;

    /// The last velocity of each MIDI channel
    int velocities[CHANNELS];

    /**
    Whether the status of an operation of the element is not a failure, which has the IOException of the Java element
    as its problem
    */
    static BOOLEAN check(int status, String *outProblem);

    static BOOLEAN importHeader(PersistenceElement &in, long length, MusHeader *outHeader, String *outProblem);
    static BOOLEAN importHeaderFields(PersistenceElement &in, long length, MusHeader *outHeader, String *outProblem);
    static BOOLEAN importInstruments(PersistenceElement &in, long count, ArrayList<int> *outInstruments,
                                     String *outProblem);

    /**
    The events of the score, up to its end or to one that is not valid
    */
    BOOLEAN importTrack(PersistenceElement &in, _MusPersistenceConversion &conversion, String *outProblem);

    /**
    The label of an event says what the event is and what time goes after it; an element that ignores the labels needs
    no text
    */
    static void describe(PersistenceLabel *label, const _MusPersistenceConversion &conversion);

    /**
    The next event, with the delay after it when it is the last one of its time
    */
    BOOLEAN importEvent(PersistenceElement &in, _MusPersistenceConversion &conversion, String *outProblem);

    /**
    What is inside the label of the event
    */
    BOOLEAN importEventFields(PersistenceElement &in, PersistenceLabel *label, _MusPersistenceConversion &conversion,
                              String *outProblem);

    /**
    The data of an event of a kind
    */
    BOOLEAN importEventData(PersistenceElement &in, int kind, int channel, _MusPersistenceConversion &conversion,
                            String *outProblem);

    /**
    The ticks up to the next events, 7 bits in each byte from the high ones
    */
    static BOOLEAN importDelay(PersistenceElement &in, _MusPersistenceConversion &conversion, String *outProblem);

    static void addSystemMessage(_MusPersistenceConversion &conversion, int channel, int controller);
    static void addControllerMessage(_MusPersistenceConversion &conversion, int channel, int controller, int value);
    static BOOLEAN skipTheRest(PersistenceElement &in, long count, String *outProblem);

  public:
    MusPersistence();

    /**
    The music of a lump, owned by the caller, or null when it is not valid MUS data. Throws java::IOException
    when the lump can not be read.
    */
    MidiSequence *importMus(PersistenceElement &in, long length, String *outProblem);

    /**
    The music of a lump with its header, owned by the caller, or null when it is not valid MUS data:
    the bytes after what was read of it are then skipped. Throws java::IOException when
    the lump can not be read.
    */
    MusScore *importScore(PersistenceElement &in, long length, String *outProblem);
};

#endif
