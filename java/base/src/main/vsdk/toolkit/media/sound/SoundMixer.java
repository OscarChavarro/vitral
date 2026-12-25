package vsdk.toolkit.media.sound;

import java.util.ArrayList;
import java.util.concurrent.locks.ReentrantLock;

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
  `PcmSoundConverter`.
- A mono device hears the mean of both sides; one with more than two channels
  has the two sides in the first ones.

The thread of the device calls `fill`; the other methods may be called from
any thread.
*/
public class SoundMixer implements SoundSource
{
    public static final int CHANNELS = 16;
    /// The channels of the music, of the effects and of what is mixed
    public static final int STEREO = 2;
    /// The panning that leaves a side as it is
    public static final int FULL_PANNING = 255;
    /// The volume that leaves the samples as they are
    public static final int MAX_VOLUME = 128;

    /**
    A sound that plays. The panning is a floating point factor that is
    truncated, as in SDL_mixer (_Eff_position_s16lsb in effect_position.c), and
    is not applied when both sides are at FULL_PANNING.
    */
    private static final class Channel
    {
        /// The sound, or null when the channel is free
        /// BORROW: sound of the caller, or null when free; must live until the channel stops.
        private PcmSound soundRef;
        private int nextFrame;
        private int left = FULL_PANNING;
        private int right = FULL_PANNING;

        /// BORROW: `inSoundRef`: sound of the caller; must live until the channel stops.
        private void play(PcmSound inSoundRef)
        {
            if ( isPlaying() ) {
                halt();
            }
            soundRef = inSoundRef.getFrameCount() > 0 ? inSoundRef : null;
            nextFrame = 0;
        }

        /**
        Stops the sound and forgets the panning
        */
        private void halt()
        {
            soundRef = null;
            setPanning(FULL_PANNING, FULL_PANNING);
        }

        private boolean isPlaying()
        {
            return soundRef != null;
        }

        private void setPanning(int inLeft, int inRight)
        {
            left = inLeft;
            right = inRight;
        }

        /**
        Adds the next frames of the sound to stereo samples, and halts after
        the last one
        */
        /// BORROW: `samplesRef`: valid during the call.
        private void addTo(short[] samplesRef, int frames)
        {
            final int frameSize = soundRef.getFrameSize();
            final int count = Math.min(soundRef.getFrameCount() - nextFrame, frames);
            /// BORROW: result of `PcmSound.getData`; valid in this method.
            final byte[] dataRef = soundRef.getData();
            // The bytes from a side to the other one: 0 for a mono sound
            final int otherSide = frameSize - 2;
            final boolean panned = left != FULL_PANNING || right != FULL_PANNING;
            final float leftFactor = left / 255.0F;
            final float rightFactor = right / 255.0F;
            int from = nextFrame * frameSize;
            for ( int i = 0; i < count; i++ ) {
                short atLeft = sampleOf(dataRef, from);
                short atRight = sampleOf(dataRef, from + otherSide);
                if ( panned ) {
                    atLeft = (short)(atLeft * leftFactor);
                    atRight = (short)(atRight * rightFactor);
                }
                samplesRef[2 * i] = saturate(samplesRef[2 * i] + atLeft);
                samplesRef[2 * i + 1] = saturate(samplesRef[2 * i + 1] + atRight);
                from += frameSize;
            }
            nextFrame += count;
            if ( nextFrame >= soundRef.getFrameCount() ) {
                halt();
            }
        }

        private static short sampleOf(byte[] data, int at)
        {
            return (short)((data[at] & 0xFF) | (data[at + 1] << 8));
        }
    }

    /// OWN: part of this object; released with it.
    private final SoundDevice device;
    private final ReentrantLock mutex;
    /// The calls to open that were not closed
    private int openCount;
    private final Channel[] channels;
    /// BORROW: source of the caller, or null; must live until it is replaced or the mixer closes.
    private SoundSource musicRef;
    /// BORROW: elements owned by the caller; each must live until `removeEffect` or the mixer
    /// closes.
    private final ArrayList<SoundSource> effects;
    /// The stereo samples of an effect, and the ones of a device that is not stereo
    private short[] effectSamples;
    private short[] mixedSamples;

    /**
    The mixer of a device, closed, which nothing else uses
    */
    /// OWN: `inDevice`: ownership passes to this mixer; released with it.
    public SoundMixer(SoundDevice inDevice)
    {
        device = inDevice;
        mutex = new ReentrantLock();
        openCount = 0;
        channels = new Channel[CHANNELS];
        for ( int i = 0; i < CHANNELS; i++ ) {
            channels[i] = new Channel();
        }
        effects = new ArrayList<SoundSource>();
        effectSamples = new short[0];
        mixedSamples = new short[0];
    }

    /**
    Opens the device the first time, near a sample rate and in periods of some
    frames; the next calls only count. False when the device does not open.
    */
    public boolean open(int sampleRate, int framesPerPeriod)
    {
        mutex.lock();
        try {
            if ( openCount == 0 && !device.open(sampleRate, STEREO, framesPerPeriod, this) ) {
                return false;
            }
            openCount++;
            return true;
        }
        finally {
            mutex.unlock();
        }
    }

    /**
    Each open needs a close. The last one closes the device and forgets the
    channels, the music and the effects.
    */
    public void close()
    {
        mutex.lock();
        try {
            if ( openCount == 0 ) {
                return;
            }
            openCount--;
            if ( openCount > 0 ) {
                return;
            }
        }
        finally {
            mutex.unlock();
        }
        // Without the lock: the thread of the device, which takes it to mix, ends here
        device.close();
        mutex.lock();
        try {
            for ( Channel channel : channels ) {
                channel.halt();
            }
            musicRef = null;
            effects.clear();
        }
        finally {
            mutex.unlock();
        }
    }

    public boolean isOpen()
    {
        mutex.lock();
        try {
            return openCount > 0;
        }
        finally {
            mutex.unlock();
        }
    }

    /**
    The sample rate of the device, 0 when it is closed
    */
    public int getSampleRate()
    {
        return isOpen() ? device.getSampleRate() : 0;
    }

    /**
    The frames of a period of the device, 0 when it is closed
    */
    public int getFramesPerPeriod()
    {
        return isOpen() ? device.getFramesPerPeriod() : 0;
    }

    /**
    Plays a sound from its start in a channel, instead of the one that it had.
    Throws IllegalArgumentException when it has not 16 bits, or one or two
    channels.
    */
    public void playChannel(int channel, PcmSound sound)
    {
        if ( sound.getBitsPerSample() != 16 || sound.getChannels() < 1 || sound.getChannels() > STEREO ) {
            throw new IllegalArgumentException("SoundMixer: a sound has to be of 16 bits, mono or stereo");
        }
        mutex.lock();
        try {
            channels[channel].play(sound);
        }
        finally {
            mutex.unlock();
        }
    }

    public void haltChannel(int channel)
    {
        mutex.lock();
        try {
            if ( channels[channel].isPlaying() ) {
                channels[channel].halt();
            }
        }
        finally {
            mutex.unlock();
        }
    }

    public boolean isPlaying(int channel)
    {
        mutex.lock();
        try {
            return channels[channel].isPlaying();
        }
        finally {
            mutex.unlock();
        }
    }

    /**
    How much of a channel is heard at each side, from 0 (nothing) to
    FULL_PANNING
    */
    public void setPanning(int channel, int left, int right)
    {
        mutex.lock();
        try {
            channels[channel].setPanning(left, right);
        }
        finally {
            mutex.unlock();
        }
    }

    /**
    The music, or null
    */
    /// BORROW: `inMusicRef`: source of the caller, or null; must live until it is replaced or the
    /// mixer closes.
    public void setMusic(SoundSource inMusicRef)
    {
        mutex.lock();
        try {
            musicRef = inMusicRef;
        }
        finally {
            mutex.unlock();
        }
    }

    /**
    A source heard over the channels
    */
    /// BORROW: `effectRef`: source of the caller; must live until `removeEffect` or the mixer
    /// closes.
    public void addEffect(SoundSource effectRef)
    {
        mutex.lock();
        try {
            effects.add(effectRef);
        }
        finally {
            mutex.unlock();
        }
    }

    /// BORROW: `effectRef`: valid during the call.
    public void removeEffect(SoundSource effectRef)
    {
        mutex.lock();
        try {
            effects.remove(effectRef);
        }
        finally {
            mutex.unlock();
        }
    }

    /**
    Keeps the device from mixing until `unlock`, to change a source that it
    plays
    */
    public void lock()
    {
        mutex.lock();
    }

    public void unlock()
    {
        mutex.unlock();
    }

    /// BORROW: `samplesRef`: valid during the call.
    @Override
    public void fill(short[] samplesRef, int frames)
    {
        mutex.lock();
        try {
            final int deviceChannels = device.getChannels();
            if ( deviceChannels == STEREO ) {
                mixStereo(samplesRef, frames);
                return;
            }
            mixedSamples = roomFor(mixedSamples, frames);
            mixStereo(mixedSamples, frames);
            spread(mixedSamples, samplesRef, frames, deviceChannels);
        }
        finally {
            mutex.unlock();
        }
    }

    /**
    The sounds of a game start while they are heard
    */
    @Override
    public boolean isLive()
    {
        return true;
    }

    /// BORROW: `samplesRef`: valid during the call.
    private void mixStereo(short[] samplesRef, int frames)
    {
        if ( musicRef != null ) {
            musicRef.fill(samplesRef, frames);
        }
        else {
            silence(samplesRef, frames * STEREO);
        }
        for ( Channel channel : channels ) {
            if ( channel.isPlaying() ) {
                channel.addTo(samplesRef, frames);
            }
        }
        /// BORROW: result of `SoundMixer.roomFor`; valid in this method.
        for ( SoundSource effectRef : effects ) {
            effectSamples = roomFor(effectSamples, frames);
            effectRef.fill(effectSamples, frames);
            for ( int i = 0; i < frames * STEREO; i++ ) {
                samplesRef[i] = saturate(samplesRef[i] + effectSamples[i]);
            }
        }
    }

    /// BORROW: `stereoRef`, `samplesRef`: valid during the call.
    private static void spread(short[] stereoRef, short[] samplesRef, int frames, int deviceChannels)
    {
        for ( int i = 0; i < frames; i++ ) {
            final short left = stereoRef[2 * i];
            final short right = stereoRef[2 * i + 1];
            for ( int channel = 0; channel < deviceChannels; channel++ ) {
                short value = 0;
                if ( deviceChannels == 1 ) {
                    value = (short)((left + right) / 2);
                }
                else if ( channel < STEREO ) {
                    value = channel == 0 ? left : right;
                }
                samplesRef[i * deviceChannels + channel] = value;
            }
        }
    }

    private static short saturate(int value)
    {
        return (short)Math.max(-32768, Math.min(32767, value));
    }

    /// BORROW (return): storage of the given buffer, or null; valid until the buffer changes its
    /// size.
    private static short[] roomFor(short[] buffer, int frames)
    {
        return buffer.length < frames * STEREO ? new short[frames * STEREO] : buffer;
    }

    /**
    The frames of a period of at most some milliseconds: the greatest power of
    two that fits, at least 1
    */
    public static int framesOfPeriod(int sampleRate, int milliseconds)
    {
        final int most = sampleRate * milliseconds / 1000;
        int frames = 1;
        while ( frames * 2 <= most ) {
            frames *= 2;
        }
        return frames;
    }

    /**
    Multiplies samples by volume / MAX_VOLUME
    */
    /// BORROW: `samplesRef`: valid during the call.
    public static void scale(short[] samplesRef, int count, int volume)
    {
        if ( volume == MAX_VOLUME ) {
            return;
        }
        for ( int i = 0; i < count; i++ ) {
            samplesRef[i] = (short)(samplesRef[i] * volume / MAX_VOLUME);
        }
    }

    /**
    Writes the silence
    */
    /// BORROW: `samplesRef`: valid during the call.
    public static void silence(short[] samplesRef, int count)
    {
        for ( int i = 0; i < count; i++ ) {
            samplesRef[i] = 0;
        }
    }
}
