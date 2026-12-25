#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"

static short saturate(long value)
{
    return (short)Math::max(-32768L, Math::min(32767L, value));
}

/// The sample of 16 bits whose first byte is at an index
static short sampleOf(const ArrayList<unsigned char> &data, long at)
{
    return (short)(data.get(at) | (data.get(at + 1) << 8));
}

_SoundMixerChannel::_SoundMixerChannel()
    : soundRef(NULL), nextFrame(0), left(SoundMixer::FULL_PANNING), right(SoundMixer::FULL_PANNING)
{
}

void _SoundMixerChannel::play(const PcmSound *inSoundRef)
{
    if (isPlaying())
    {
        halt();
    }
    soundRef = inSoundRef->getFrameCount() > 0 ? inSoundRef : NULL;
    nextFrame = 0;
}

void _SoundMixerChannel::halt()
{
    soundRef = NULL;
    setPanning(SoundMixer::FULL_PANNING, SoundMixer::FULL_PANNING);
}

BOOLEAN _SoundMixerChannel::isPlaying() const
{
    return soundRef != NULL;
}

void _SoundMixerChannel::setPanning(int inLeft, int inRight)
{
    left = inLeft;
    right = inRight;
}

void _SoundMixerChannel::addTo(short *samplesRef, int frames)
{
    const long frameSize = soundRef->getFrameSize();
    const int count = (int)Math::min(soundRef->getFrameCount() - nextFrame, (long)frames);
    const ArrayList<unsigned char> &data = soundRef->getData();
    // The bytes from a side to the other one: 0 for a mono sound
    const long otherSide = frameSize - 2;
    const BOOLEAN panned = left != SoundMixer::FULL_PANNING || right != SoundMixer::FULL_PANNING;
    const float leftFactor = (float)left / 255.0F;
    const float rightFactor = (float)right / 255.0F;
    long from = nextFrame * frameSize;
    int i;
    for (i = 0; i < count; i++)
    {
        short atLeft = sampleOf(data, from);
        short atRight = sampleOf(data, from + otherSide);
        if (panned)
        {
            // In variables: some compilers multiply with more bits than a float
            const float panLeft = (float)atLeft * leftFactor;
            const float panRight = (float)atRight * rightFactor;
            atLeft = (short)panLeft;
            atRight = (short)panRight;
        }
        samplesRef[2 * i] = saturate((long)samplesRef[2 * i] + atLeft);
        samplesRef[2 * i + 1] = saturate((long)samplesRef[2 * i + 1] + atRight);
        from += frameSize;
    }
    nextFrame += count;
    if (nextFrame >= soundRef->getFrameCount())
    {
        halt();
    }
}

SoundMixer::SoundMixer(SoundDevice *inDevice)
    : device(inDevice), mutex(), openCount(0), musicRef(NULL), effects(), effectSamples(), mixedSamples()
{
}

// The device stops asking this source while it is whole
SoundMixer::~SoundMixer()
{
    device->close();
    delete device;
}

ReentrantLock &SoundMixer::getMutex() const
{
    return ((SoundMixer *)this)->mutex;
}

BOOLEAN SoundMixer::open(long sampleRate, int framesPerPeriod)
{
    ReentrantLockGuard guard(mutex);
    if (openCount == 0 && !device->open(sampleRate, STEREO, framesPerPeriod, this))
    {
        return FALSE;
    }
    openCount++;
    return TRUE;
}

void SoundMixer::close()
{
    {
        ReentrantLockGuard guard(mutex);
        if (openCount == 0)
        {
            return;
        }
        openCount--;
        if (openCount > 0)
        {
            return;
        }
    }
    // Without the lock: the thread of the device, which takes it to mix, ends here
    device->close();
    ReentrantLockGuard guard(mutex);
    int i;
    for (i = 0; i < CHANNELS; i++)
    {
        channels[i].halt();
    }
    musicRef = NULL;
    effects.clear();
}

BOOLEAN SoundMixer::isOpen() const
{
    ReentrantLockGuard guard(getMutex());
    return openCount > 0;
}

long SoundMixer::getSampleRate() const
{
    return isOpen() ? device->getSampleRate() : 0;
}

int SoundMixer::getFramesPerPeriod() const
{
    return isOpen() ? device->getFramesPerPeriod() : 0;
}

void SoundMixer::playChannel(int channel, const PcmSound &sound)
{
    if (sound.getBitsPerSample() != 16 || sound.getChannels() < 1 || sound.getChannels() > STEREO)
    {
        throw IllegalArgumentException("SoundMixer: a sound has to be of 16 bits, mono or stereo");
    }
    ReentrantLockGuard guard(mutex);
    channels[channel].play(&sound);
}

void SoundMixer::haltChannel(int channel)
{
    ReentrantLockGuard guard(mutex);
    if (channels[channel].isPlaying())
    {
        channels[channel].halt();
    }
}

BOOLEAN SoundMixer::isPlaying(int channel) const
{
    ReentrantLockGuard guard(getMutex());
    return channels[channel].isPlaying();
}

void SoundMixer::setPanning(int channel, int left, int right)
{
    ReentrantLockGuard guard(mutex);
    channels[channel].setPanning(left, right);
}

void SoundMixer::setMusic(SoundSource *inMusicRef)
{
    ReentrantLockGuard guard(mutex);
    musicRef = inMusicRef;
}

void SoundMixer::addEffect(SoundSource *effectRef)
{
    ReentrantLockGuard guard(mutex);
    effects.add(effectRef);
}

void SoundMixer::removeEffect(SoundSource *effectRef)
{
    ReentrantLockGuard guard(mutex);
    const long index = effects.indexOf(effectRef);
    if (index >= 0)
    {
        effects.remove(index);
    }
}

void SoundMixer::lock()
{
    mutex.lock();
}

void SoundMixer::unlock()
{
    mutex.unlock();
}

void SoundMixer::fill(short *samplesRef, int frames)
{
    ReentrantLockGuard guard(mutex);
    const int deviceChannels = device->getChannels();
    if (deviceChannels == STEREO)
    {
        mixStereo(samplesRef, frames);
        return;
    }
    /// BORROW: result of `SoundMixer::roomFor`; valid in this function; never deleted here.
    short *stereoRef = roomFor(mixedSamples, frames);
    mixStereo(stereoRef, frames);
    spread(stereoRef, samplesRef, frames, deviceChannels);
}

BOOLEAN SoundMixer::isLive() const
{
    return TRUE;
}

void SoundMixer::mixStereo(short *samplesRef, int frames)
{
    int i;
    long j;
    if (musicRef != NULL)
    {
        musicRef->fill(samplesRef, frames);
    }
    else
    {
        silence(samplesRef, frames * STEREO);
    }
    for (i = 0; i < CHANNELS; i++)
    {
        if (channels[i].isPlaying())
        {
            channels[i].addTo(samplesRef, frames);
        }
    }
    for (j = 0; j < effects.size(); j++)
    {
        /// BORROW: result of `SoundMixer::roomFor`; valid in this function; never deleted here.
        short *effectRef = roomFor(effectSamples, frames);
        effects.get(j)->fill(effectRef, frames);
        for (i = 0; i < frames * STEREO; i++)
        {
            samplesRef[i] = saturate((long)samplesRef[i] + effectRef[i]);
        }
    }
}

void SoundMixer::spread(const short *stereoRef, short *samplesRef, int frames, int deviceChannels)
{
    int i;
    for (i = 0; i < frames; i++)
    {
        const short left = stereoRef[2 * i];
        const short right = stereoRef[2 * i + 1];
        int channel;
        for (channel = 0; channel < deviceChannels; channel++)
        {
            short value = 0;
            if (deviceChannels == 1)
            {
                value = (short)(((long)left + right) / 2);
            }
            else if (channel < STEREO)
            {
                value = channel == 0 ? left : right;
            }
            samplesRef[i * deviceChannels + channel] = value;
        }
    }
}

short *SoundMixer::roomFor(ArrayList<short> &buffer, int frames)
{
    while (buffer.size() < (long)frames * STEREO)
    {
        buffer.add(0);
    }
    return buffer.size() > 0 ? &buffer.get(0) : (short *)NULL;
}

long SoundMixer::framesOfPeriod(long sampleRate, long milliseconds)
{
    const long most = sampleRate * milliseconds / 1000;
    long frames = 1;
    while (frames * 2 <= most)
    {
        frames *= 2;
    }
    return frames;
}

void SoundMixer::scale(short *samplesRef, int count, int volume)
{
    int i;
    if (volume == MAX_VOLUME)
    {
        return;
    }
    for (i = 0; i < count; i++)
    {
        samplesRef[i] = (short)((long)samplesRef[i] * volume / MAX_VOLUME);
    }
}

void SoundMixer::silence(short *samplesRef, int count)
{
    int i;
    for (i = 0; i < count; i++)
    {
        samplesRef[i] = 0;
    }
}
