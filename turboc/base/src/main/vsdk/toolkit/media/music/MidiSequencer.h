#ifndef __VSDK_MIDI_SEQUENCER__
#define __VSDK_MIDI_SEQUENCER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEngine.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class MidiSequence;
class MidiSynthesizer;
class SoundDevice;

/**
The `MidiEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens
while it plays: it is the source of its samples, and gives each event to the
synthesizer at its frame. The notes that started before the position from which
it plays are not heard.

It can loop: the sequence starts again at its last event, in the same samples,
and the notes that were released fade over its start.

The thread of the device calls `fill`, so the music does not wait for what the
thread of the player does.

C++ port of Java's `vsdk.toolkit.media.music.MidiSequencer`.
C++ port note: the synthesizer and the device are not owned. The time is in
milliseconds, since the nanoseconds do not fit in the integers of Turbo C++.
*/
class MidiSequencer : public MidiEngine, public SoundSource
{
  public:
    static const long SAMPLE_RATE;
    enum { STEREO = 2 };
    /// The periods of a second: how often the device asks for samples
    enum { PERIODS_PER_SECOND = 50 };
    /// The periods given to the device that are not heard yet
    enum { PERIODS_AHEAD = 2 };

  private:
    /// BORROW: synthesizer of the caller; must outlive this object; never deleted here.
    MidiSynthesizer &synthesizer;
    /// BORROW: sound device of the caller; must outlive this object; never deleted here.
    SoundDevice &device;
    ArrayList<MidiEvent> events;
    /// The second of each event
    ArrayList<double> times;
    int volumes[GeneralMidi::CHANNELS];
    int pans[GeneralMidi::CHANNELS];
    BOOLEAN audible[GeneralMidi::CHANNELS];
    BOOLEAN playing;
    BOOLEAN looping;
    /// The first event that was not given to the synthesizer
    long nextEvent;
    /// Where the samples given to the device start, in seconds (before 0 when the sequence started again in them), and
    /// their frames
    double start;
    long framesGiven;
    /// When the device asked for the last ones, in milliseconds
    long long lastFillTime;
    ReentrantLock mutex;

    ReentrantLock &getMutex() const;

    /**
    The samples given without the ones that wait in the device, and what passed
    since they were given, so that the position does not go from period to period
    */
    double getHeardPosition() const;

    void changeMixerValue(int channel, MidiEventController controller, int value, int defaultValue);

    /**
    The value that the events given before left in a controller
    */
    int findValue(int channel, MidiEventController controller, int defaultValue) const;

    void goTo(double seconds);

    /**
    The synthesizer as the events before the position leave it
    */
    void prepare();

    void giveMixerValue(int channel, MidiEventController controller, int value);

    /**
    Gives an event to the synthesizer, but a volume or a pan of a channel that
    has its own
    */
    void give(const MidiEvent &event);

    /**
    The first event is in a frame of the samples given, and the channels have the
    values of General MIDI. The synthesizer is not reset, which would cut the notes
    that fade.
    */
    void startAgain(long frame, long rate);

    double frameOf(long event, long rate) const;

  public:
    /**
    The device is of this sequencer, which opens it and closes it
    */
    MidiSequencer(const MidiSequence &sequence, MidiSynthesizer &inSynthesizer, SoundDevice &inDevice);

    virtual BOOLEAN play(double second);

    /**
    The synthesizer is silenced too: the one of another program goes on with its
    notes when nobody asks for samples
    */
    virtual void stop();

    virtual BOOLEAN isPlaying() const;

    virtual double getPosition() const;

    virtual void setVolume(int channel, int volume);

    virtual void setPan(int channel, int pan);

    virtual void setAudible(int channel, BOOLEAN inAudible);

    /**
    Whether the sequence starts again when it ends, without a silence between
    */
    void setLooping(BOOLEAN inLooping);

    /**
    The next frames: the ones up to each event, and the event
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void fill(short *samplesRef, int frames);

    /**
    The channels change while they are heard
    */
    virtual BOOLEAN isLive() const;
};

inline BOOLEAN MidiSequencer::isLive() const
{
    return TRUE;
}

#endif
