#ifndef __VSDK_MUS_PERSISTENCE__
#define __VSDK_MUS_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class DoomLumpBytes;
class MidiSequence;
class PersistenceElement;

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
class MusPersistence
{
  private:
    enum { HEADER_SIZE = 14 };
    // The events of MUS
    enum { RELEASE_KEY = 0x00 };
    enum { PRESS_KEY = 0x10 };
    enum { PITCH_WHEEL = 0x20 };
    enum { SYSTEM_EVENT = 0x30 };
    enum { CHANGE_CONTROLLER = 0x40 };
    enum { SCORE_END = 0x60 };
    // The events of MIDI
    enum { MIDI_RELEASE_KEY = 0x80 };
    enum { MIDI_PRESS_KEY = 0x90 };
    enum { MIDI_CHANGE_CONTROLLER = 0xB0 };
    enum { MIDI_CHANGE_PATCH = 0xC0 };
    enum { MIDI_PITCH_WHEEL = 0xE0 };
    enum { ALL_NOTES_OFF = 0x7B };
    // The MIDI controllers of the MUS controllers
    static const long CONTROLLERS[15];

  public:
    enum { CHANNELS = 16 };
    enum { DIVISION = 70 };
    enum { MUS_PERCUSSION = 15 };
    enum { MIDI_PERCUSSION = 9 };

  private:
    unsigned char velocities[CHANNELS];
    unsigned long queuedTime;

    /**
    The reading of one score: its bytes, where it goes, its MIDI channels and the track made
    */
    class Conversion
    {
      private:
        MusPersistence &reader;
        const DoomLumpBytes &lump;
        long position;
        long channelMap[CHANNELS];
        ArrayList<unsigned char> track;

        void put(long value);
        void writeTime();
        void writeEvent(long status, long first);
        void writeEvent(long status, long first, long second);
        void writeController(long channel, long control, long value);
        long allocateMidiChannel() const;

      public:
        Conversion(MusPersistence &inReader, const DoomLumpBytes &inLump, long start);
        /**
        A byte of the score in value; false at its end
        */
        BOOLEAN getByte(long &value);
        long getMidiChannel(long musChannel);
        void writePressKey(long channel, long key, long velocity);
        void writeReleaseKey(long channel, long key);
        void writePitchWheel(long channel, long wheel);
        void writeChangePatch(long channel, long patch);
        void writeChangeController(long channel, long control, long value);
        void writeEndTrack();
        const ArrayList<unsigned char> &getTrack() const;
    };

    /**
    Reads the events of the score; false when they are not valid
    */
    BOOLEAN convert(Conversion &conversion);

  public:
    MusPersistence();

    /**
    The music of a lump, owned by the caller, or null when it is not valid MUS data. Throws java::IOException
    when the lump can not be read.
    */
    MidiSequence *importMus(PersistenceElement &in, long length, String *outProblem);
};

inline const ArrayList<unsigned char> &MusPersistence::Conversion::getTrack() const
{
    return track;
}

#endif
