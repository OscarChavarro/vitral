#ifndef __VSDK_MUS_PERSISTENCE__
#define __VSDK_MUS_PERSISTENCE__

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
    static constexpr int HEADER_SIZE = 14;
    // The events of MUS
    static constexpr int RELEASE_KEY = 0x00;
    static constexpr int PRESS_KEY = 0x10;
    static constexpr int PITCH_WHEEL = 0x20;
    static constexpr int SYSTEM_EVENT = 0x30;
    static constexpr int CHANGE_CONTROLLER = 0x40;
    static constexpr int SCORE_END = 0x60;
    // The events of MIDI
    static constexpr int MIDI_RELEASE_KEY = 0x80;
    static constexpr int MIDI_PRESS_KEY = 0x90;
    static constexpr int MIDI_CHANGE_CONTROLLER = 0xB0;
    static constexpr int MIDI_CHANGE_PATCH = 0xC0;
    static constexpr int MIDI_PITCH_WHEEL = 0xE0;
    static constexpr int ALL_NOTES_OFF = 0x7B;
    // The MIDI controllers of the MUS controllers
    static constexpr int CONTROLLERS[] = { 0x00, 0x20, 0x01, 0x07, 0x0A, 0x0B, 0x5B, 0x5D,
                                           0x40, 0x43, 0x78, 0x7B, 0x7E, 0x7F, 0x79 };

  public:
    static constexpr int CHANNELS = 16;
    static constexpr int DIVISION = 70;
    static constexpr int MUS_PERCUSSION = 15;
    static constexpr int MIDI_PERCUSSION = 9;

  private:
    unsigned char velocities[CHANNELS];
    unsigned int queuedTime;

    /**
    The reading of one score: its bytes, where it goes, its MIDI channels and the track made
    */
    class Conversion
    {
      private:
        MusPersistence &reader;
        const DoomLumpBytes &lump;
        int position;
        int channelMap[CHANNELS];
        java::ArrayList<unsigned char> track;

        void put(int value);
        void writeTime();
        void writeEvent(int status, int first);
        void writeEvent(int status, int first, int second);
        void writeController(int channel, int control, int value);
        int allocateMidiChannel() const;

      public:
        Conversion(MusPersistence &inReader, const DoomLumpBytes &inLump, int start);
        /**
        A byte of the score in value; false at its end
        */
        bool getByte(int &value);
        int getMidiChannel(int musChannel);
        void writePressKey(int channel, int key, int velocity);
        void writeReleaseKey(int channel, int key);
        void writePitchWheel(int channel, int wheel);
        void writeChangePatch(int channel, int patch);
        void writeChangeController(int channel, int control, int value);
        void writeEndTrack();
        const java::ArrayList<unsigned char> &getTrack() const;
    };

    /**
    Reads the events of the score; false when they are not valid
    */
    bool convert(Conversion &conversion);

  public:
    MusPersistence();

    /**
    The music of a lump, owned by the caller, or null when it is not valid MUS data. Throws java::IOException
    when the lump can not be read.
    */
    MidiSequence *importMus(PersistenceElement &in, int length);
};

inline const java::ArrayList<unsigned char> &MusPersistence::Conversion::getTrack() const
{
    return track;
}

#endif
