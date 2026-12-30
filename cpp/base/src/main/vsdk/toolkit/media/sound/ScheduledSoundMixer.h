#ifndef __VSDK_SCHEDULED_SOUND_MIXER__
#define __VSDK_SCHEDULED_SOUND_MIXER__

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/sound/SoundClock.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class PcmSound;
class SoundDevice;

/**
Plays sounds at chosen times of the clock of the computer
(`java::System::nanoTime`), each one in one channel of the device or in all of
them. The device goes on sounding, in silence, when there is nothing to play: a
card or a monitor that sleeps loses the start of the next sound.

The time of a sound is the one at which its first frame is heard, as the device
tells it (`SoundDevice::getTimestamp`). It is rounded to a whole frame. A
sound whose time has passed starts at once, and its playback says how late.

The thread of the device calls `fill`; the other methods may be called from any
thread.
*/
class ScheduledSoundMixer : public SoundSource
{
  public:
    static constexpr int ALL_CHANNELS = -1;
    /// The time of a sound that is played as soon as possible
    static constexpr long long AS_SOON_AS_POSSIBLE = 0;

    /**
    What happened with a sound that was given to `play`
    */
    class Playback
    {
      private:
        long long id;
        long long requestedNanoTime;
        /// -1 until the device takes its first frame
        long long firstFrame;
        long long takenNanoTime;
        long long lateFrames;

      public:
        Playback();
        Playback(long long inId, long long inRequestedNanoTime);
        void start(long long inFirstFrame, long long inTakenNanoTime, long long inLateFrames);
        long long getId() const;
        long long getRequestedNanoTime() const;
        bool isStarted() const;
        long long getFirstFrame() const;

        /**
        When the device asked for its first frame
        */
        long long getTakenNanoTime() const;

        /**
        The frames that it started after its time; 0 when it was in time or
        had none
        */
        long long getLateFrames() const;
    };

  private:
    static constexpr int REMEMBERED_PLAYBACKS = 256;

    class Voice
    {
      private:
        /// BORROW: sound of the caller; must live until the voice ends or `silence`; never
        /// deleted here.
        const PcmSound *soundRef;
        int channel;
        double gain;
        Playback playback;

      public:
        Voice();
        /// BORROW: `inSoundRef`: sound of the caller; must live until the voice ends; never
        /// deleted here.
        Voice(const PcmSound *inSoundRef, int inChannel, double inGain, const Playback &inPlayback);
        Playback &getPlayback();

        /**
        Adds what it has in some frames of the device, from `nextFrame`; false
        when nothing is left after them
        */
        /// BORROW: `mixedRef`: valid during the call; never deleted here.
        bool addTo(double *mixedRef, int frames, int deviceChannels, long long nextFrame) const;
    };

    /// OWN: deleted in the destructor.
    SoundDevice *device;
    mutable java::ReentrantLock mutex;
    // Protected by the lock
    java::ArrayList<Voice> voices;
    java::ArrayList<Playback> playbacks;
    java::ArrayList<double> mixed;
    SoundClock clock;
    long long nextFrame;
    long long lastTimestampFrame;
    long long lastUnderrunCount;
    long long lastId;

    void updateClock(long long now);
    void remember(const Playback &playback);
    bool startIfItIsTime(Voice &voice, int frames, long long now);

    ScheduledSoundMixer(const ScheduledSoundMixer &other);
    ScheduledSoundMixer &operator=(const ScheduledSoundMixer &other);

  public:
    /// OWN: `inDevice`: ownership passes to this mixer; deleted in the destructor.
    explicit ScheduledSoundMixer(SoundDevice *inDevice);
    ~ScheduledSoundMixer() override;

    /**
    Opens the device near a format; false when it does not open
    */
    bool open(int sampleRate, int channels, int framesPerPeriod);
    void close();

    /**
    The device, for its format and its state
    */
    /// BORROW (return): device of this mixer; never deleted by the caller.
    const SoundDevice *getDevice() const;

    /**
    Plays a sound of 16 bits and of the sample rate of the device. One channel of
    the device has the mean of the channels of the sound. It gives the id of the
    playback. Throws java::IllegalArgumentException when the sound has another
    format or there is no such channel. The sound is not owned.
    */
    long long play(const PcmSound &sound, long long heardNanoTime, double gain, int channel = ALL_CHANNELS);

    /**
    What is known of a playback, one of the last ones; false when it is not
    remembered
    */
    bool getPlayback(long long id, Playback &playback) const;

    /**
    True when no sound waits nor is heard
    */
    bool isIdle() const;

    /**
    Forgets every sound: from the next period there is silence
    */
    void silence();

    /**
    When a frame is heard, 0 while it is not known
    */
    long long getNanoTimeOf(long long frame) const;

    /**
    The time from now until a sound that is played as soon as possible is
    heard, in nanoseconds: the soonest that can be asked for
    */
    long long getShortestDelay() const;

    /**
    A copy of the clock of the card
    */
    SoundClock getClock() const;

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    void fill(short *samplesRef, int frames) override;

    /**
    Its sounds are asked for while others are heard
    */
    bool isLive() const override;
};

#endif
