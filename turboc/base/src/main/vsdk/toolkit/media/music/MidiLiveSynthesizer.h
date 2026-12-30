#ifndef __VSDK_MIDI_LIVE_SYNTHESIZER__
#define __VSDK_MIDI_LIVE_SYNTHESIZER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/music/MidiLiveEngine.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class MidiEvent;
class MidiSynthesizer;
class SoundDevice;

/**
The `MidiLiveEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens with the first message and asks it for
the samples in its thread

C++ port of Java's `vsdk.toolkit.media.music.MidiLiveSynthesizer`.
C++ port note: the synthesizer and the device are not owned. The wave has half the frames, which fit in a segment of
the memory of DOS.
*/
class MidiLiveSynthesizer : public MidiLiveEngine, public SoundSource
{
  public:
    static const long SAMPLE_RATE;
    enum { STEREO = 2 };
    /// The periods of a second: the shorter they are, the sooner a note is heard
    enum { PERIODS_PER_SECOND = 100 };
    /// The frames of the wave that are kept
    enum { WAVE_FRAMES = 4096 };

  private:
    /// BORROW: synthesizer of the caller; must outlive this object; never deleted here.
    MidiSynthesizer &synthesizer;
    /// BORROW: sound device of the caller; must outlive this object; never deleted here.
    SoundDevice &device;
    /// The last samples, around `nextFrame`, where the next one goes
    double wave[WAVE_FRAMES];
    int nextFrame;
    long sampleRate;
    BOOLEAN playing;
    ReentrantLock mutex;

    void give(const MidiEvent &event);

    void open();

    void changeRate(long rate);

  public:
    /**
    The device is of this engine, which opens it and closes it
    */
    MidiLiveSynthesizer(MidiSynthesizer &inSynthesizer, SoundDevice &inDevice);

    virtual void processEvent(const MidiEvent &event);

    virtual void stop();

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void fill(short *samplesRef, int frames);

    virtual BOOLEAN isLive() const;

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void readWave(double *samplesRef, int count);

    virtual long getSampleRate() const;
};

inline BOOLEAN MidiLiveSynthesizer::isLive() const
{
    return TRUE;
}

inline long MidiLiveSynthesizer::getSampleRate() const
{
    return sampleRate;
}

#endif
