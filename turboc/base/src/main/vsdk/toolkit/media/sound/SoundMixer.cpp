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
    : sound(NULL), nextFrame(0), left(SoundMixer::FULL_PANNING), right(SoundMixer::FULL_PANNING)
{
}

void _SoundMixerChannel::play(const PcmSound *inSound)
{
    if (isPlaying())
    {
        halt();
    }
    sound = inSound->getFrameCount() > 0 ? inSound : NULL;
    nextFrame = 0;
}

void _SoundMixerChannel::halt()
{
    sound = NULL;
    setPanning(SoundMixer::FULL_PANNING, SoundMixer::FULL_PANNING);
}

BOOLEAN _SoundMixerChannel::isPlaying() const
{
    return sound != NULL;
}

void _SoundMixerChannel::setPanning(int inLeft, int inRight)
{
    left = inLeft;
    right = inRight;
}

void _SoundMixerChannel::addTo(short *samples, int frames)
{
    const long frameSize = sound->getFrameSize();
    const int count = (int)Math::min(sound->getFrameCount() - nextFrame, (long)frames);
    const ArrayList<unsigned char> &data = sound->getData();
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
        samples[2 * i] = saturate((long)samples[2 * i] + atLeft);
        samples[2 * i + 1] = saturate((long)samples[2 * i + 1] + atRight);
        from += frameSize;
    }
    nextFrame += count;
    if (nextFrame >= sound->getFrameCount())
    {
        halt();
    }
}

SoundMixer::SoundMixer(SoundDevice *inDevice)
    : device(inDevice), mutex(), openCount(0), music(NULL), effects(), effectSamples(), mixedSamples()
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
    music = NULL;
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

void SoundMixer::setMusic(SoundSource *inMusic)
{
    ReentrantLockGuard guard(mutex);
    music = inMusic;
}

void SoundMixer::addEffect(SoundSource *effect)
{
    ReentrantLockGuard guard(mutex);
    effects.add(effect);
}

void SoundMixer::removeEffect(SoundSource *effect)
{
    ReentrantLockGuard guard(mutex);
    const long index = effects.indexOf(effect);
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

void SoundMixer::fill(short *samples, int frames)
{
    ReentrantLockGuard guard(mutex);
    const int deviceChannels = device->getChannels();
    if (deviceChannels == STEREO)
    {
        mixStereo(samples, frames);
        return;
    }
    short *stereo = roomFor(mixedSamples, frames);
    mixStereo(stereo, frames);
    spread(stereo, samples, frames, deviceChannels);
}

BOOLEAN SoundMixer::isLive() const
{
    return TRUE;
}

void SoundMixer::mixStereo(short *samples, int frames)
{
    int i;
    long j;
    if (music != NULL)
    {
        music->fill(samples, frames);
    }
    else
    {
        silence(samples, frames * STEREO);
    }
    for (i = 0; i < CHANNELS; i++)
    {
        if (channels[i].isPlaying())
        {
            channels[i].addTo(samples, frames);
        }
    }
    for (j = 0; j < effects.size(); j++)
    {
        short *effect = roomFor(effectSamples, frames);
        effects.get(j)->fill(effect, frames);
        for (i = 0; i < frames * STEREO; i++)
        {
            samples[i] = saturate((long)samples[i] + effect[i]);
        }
    }
}

void SoundMixer::spread(const short *stereo, short *samples, int frames, int deviceChannels)
{
    int i;
    for (i = 0; i < frames; i++)
    {
        const short left = stereo[2 * i];
        const short right = stereo[2 * i + 1];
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
            samples[i * deviceChannels + channel] = value;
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

void SoundMixer::scale(short *samples, int count, int volume)
{
    int i;
    if (volume == MAX_VOLUME)
    {
        return;
    }
    for (i = 0; i < count; i++)
    {
        samples[i] = (short)((long)samples[i] * volume / MAX_VOLUME);
    }
}

void SoundMixer::silence(short *samples, int count)
{
    int i;
    for (i = 0; i < count; i++)
    {
        samples[i] = 0;
    }
}
