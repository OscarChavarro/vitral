#ifndef __VSDK_SOUND_MIXER__
#define __VSDK_SOUND_MIXER__

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class PcmSound;
class SoundDevice;

/**
A sound that plays in a `SoundMixer` (internal to it). The panning is a
floating point factor that is truncated, as in SDL_mixer
(_Eff_position_s16lsb in effect_position.c), and is not applied when both
sides are at SoundMixer::FULL_PANNING.

C++ port note: legacy compilers do not let a nested class use the members of
the mixer, so it is out of it.
*/
class _SoundMixerChannel
{
  private:
    /// The sound, or NULL when the channel is free
    /// BORROW: sound of the caller, or null when free; must live until the channel stops; never
    /// deleted here.
    const PcmSound *soundRef;
    long nextFrame;
    int left;
    int right;

  public:
    _SoundMixerChannel();
    /// BORROW: `inSoundRef`: sound of the caller; must live until the channel stops; never deleted
    /// here.
    void play(const PcmSound *inSoundRef);

    /**
    Stops the sound and forgets the panning
    */
    void halt();
    BOOLEAN isPlaying() const;
    void setPanning(int inLeft, int inRight);

    /**
    Adds the next frames of the sound to stereo samples, and halts after
    the last one
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    void addTo(short *samplesRef, int frames);
};

/**
The mixer of the sounds of a game: what a `SoundDevice` plays when several
sounds are heard at once. It mixes in stereo, with the arithmetic of
SDL_mixer 2.0.4 (mix_channels in mixer.c): the music first, then each playing
channel through its panning, added with saturation, and then the effects in
the order in which they were added.

- The music and the effects are sources of signed samples of 16 bits in
  stereo, at the sample rate of the mixer, whatever the device has.
- A channel plays a `PcmSound` of 16 bits, mono or stereo, one frame for each
  frame of the device: a sound of another format is converted before with
  `PcmSoundConverter`. The sounds are not owned, and must live until their
  channel stops.
- A mono device hears the mean of both sides; one with more than two channels
  has the two sides in the first ones.

The thread of the device calls `fill`; the other methods may be called from
any thread.

C++ port of Java's `vsdk.toolkit.media.sound.SoundMixer`.
*/
class SoundMixer : public SoundSource
{
  public:
    enum { CHANNELS = 16 };
    /// The channels of the music, of the effects and of what is mixed
    enum { STEREO = 2 };
    /// The panning that leaves a side as it is
    enum { FULL_PANNING = 255 };
    /// The volume that leaves the samples as they are
    enum { MAX_VOLUME = 128 };

  private:
    /// OWN: deleted in `SoundMixer::~SoundMixer`.
    SoundDevice *device;
    ReentrantLock mutex;
    /// The calls to open that were not closed
    int openCount;
    _SoundMixerChannel channels[CHANNELS];
    /// BORROW: source of the caller, or null; must live until it is replaced or the mixer closes;
    /// never deleted here.
    SoundSource *musicRef;
    /// BORROW: elements owned by the caller; each must live until `removeEffect` or the mixer
    /// closes; never deleted here.
    ArrayList<SoundSource *> effects;
    /// The stereo samples of an effect, and the ones of a device that is not stereo
    ArrayList<short> effectSamples;
    ArrayList<short> mixedSamples;

    /**
    Locking changes the lock (no `mutable` in Turbo C++ 3.0)
    */
    ReentrantLock &getMutex() const;
    /// BORROW (return): storage of the given buffer, or null; valid until the buffer changes its
    /// size; never deleted by the caller.
    static short *roomFor(ArrayList<short> &buffer, int frames);

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    void mixStereo(short *samplesRef, int frames);
    /// BORROW: `stereoRef`, `samplesRef`: valid during the call; never deleted here.
    static void spread(const short *stereoRef, short *samplesRef, int frames, int deviceChannels);

    SoundMixer(const SoundMixer &other);
    SoundMixer &operator=(const SoundMixer &other);

  public:
    /**
    The mixer of a device, closed, which it owns
    */
    /// OWN: `inDevice`: ownership passes to this mixer; deleted in the destructor.
    explicit SoundMixer(SoundDevice *inDevice);
    virtual ~SoundMixer();

    /**
    Opens the device the first time, near a sample rate and in periods of some
    frames; the next calls only count. FALSE when the device does not open.
    */
    BOOLEAN open(long sampleRate, int framesPerPeriod);

    /**
    Each open needs a close. The last one closes the device and forgets the
    channels, the music and the effects.
    */
    void close();
    BOOLEAN isOpen() const;

    /**
    The sample rate of the device, 0 when it is closed
    */
    long getSampleRate() const;

    /**
    The frames of a period of the device, 0 when it is closed
    */
    int getFramesPerPeriod() const;

    /**
    Plays a sound from its start in a channel, instead of the one that it had.
    Throws IllegalArgumentException when it has not 16 bits, or one or two
    channels.
    */
    void playChannel(int channel, const PcmSound &sound);
    void haltChannel(int channel);
    BOOLEAN isPlaying(int channel) const;

    /**
    How much of a channel is heard at each side, from 0 (nothing) to
    FULL_PANNING
    */
    void setPanning(int channel, int left, int right);

    /**
    The music, which is not owned, or NULL
    */
    /// BORROW: `inMusicRef`: source of the caller, or null; must live until it is replaced or the
    /// mixer closes; never deleted here.
    void setMusic(SoundSource *inMusicRef);

    /**
    A source heard over the channels, which is not owned
    */
    /// BORROW: `effectRef`: source of the caller; must live until `removeEffect` or the mixer
    /// closes; never deleted here.
    void addEffect(SoundSource *effectRef);
    /// BORROW: `effectRef`: valid during the call; never deleted here.
    void removeEffect(SoundSource *effectRef);

    /**
    Keeps the device from mixing until `unlock`, to change a source that it
    plays
    */
    void lock();
    void unlock();

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void fill(short *samplesRef, int frames);

    /**
    The sounds of a game start while they are heard
    */
    virtual BOOLEAN isLive() const;

    /**
    The frames of a period of at most some milliseconds: the greatest power of
    two that fits, at least 1
    */
    static long framesOfPeriod(long sampleRate, long milliseconds);

    /**
    Multiplies samples by volume / MAX_VOLUME
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    static void scale(short *samplesRef, int count, int volume);

    /**
    Writes the silence
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    static void silence(short *samplesRef, int count);
};

#endif
