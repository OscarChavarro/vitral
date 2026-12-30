#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/ScheduledSoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"

constexpr int ScheduledSoundMixer::ALL_CHANNELS;
constexpr long long ScheduledSoundMixer::AS_SOON_AS_POSSIBLE;
constexpr int ScheduledSoundMixer::REMEMBERED_PLAYBACKS;

ScheduledSoundMixer::Playback::Playback()
    : id(0), requestedNanoTime(0), firstFrame(-1), takenNanoTime(0), lateFrames(0)
{
}

ScheduledSoundMixer::Playback::Playback(long long inId, long long inRequestedNanoTime)
    : id(inId), requestedNanoTime(inRequestedNanoTime), firstFrame(-1), takenNanoTime(0), lateFrames(0)
{
}

void ScheduledSoundMixer::Playback::start(long long inFirstFrame, long long inTakenNanoTime, long long inLateFrames)
{
    firstFrame = inFirstFrame;
    takenNanoTime = inTakenNanoTime;
    lateFrames = inLateFrames;
}

long long ScheduledSoundMixer::Playback::getId() const
{
    return id;
}

long long ScheduledSoundMixer::Playback::getRequestedNanoTime() const
{
    return requestedNanoTime;
}

bool ScheduledSoundMixer::Playback::isStarted() const
{
    return firstFrame >= 0;
}

long long ScheduledSoundMixer::Playback::getFirstFrame() const
{
    return firstFrame;
}

long long ScheduledSoundMixer::Playback::getTakenNanoTime() const
{
    return takenNanoTime;
}

long long ScheduledSoundMixer::Playback::getLateFrames() const
{
    return lateFrames;
}

ScheduledSoundMixer::Voice::Voice() : soundRef(nullptr), channel(ALL_CHANNELS), gain(0.0), playback()
{
}

ScheduledSoundMixer::Voice::Voice(const PcmSound *inSoundRef, int inChannel, double inGain,
                                  const Playback &inPlayback)
    : soundRef(inSoundRef), channel(inChannel), gain(inGain), playback(inPlayback)
{
}

ScheduledSoundMixer::Playback &ScheduledSoundMixer::Voice::getPlayback()
{
    return playback;
}

bool ScheduledSoundMixer::Voice::addTo(double *mixedRef, int frames, int deviceChannels, long long nextFrame) const
{
    const long long start = playback.getFirstFrame();
    const long long end = start + soundRef->getFrameCount();
    const int soundChannels = soundRef->getChannels();
    const bool isSpread = channel == ALL_CHANNELS && soundChannels == deviceChannels;
    for (int i = 0; i < frames; i++)
    {
        const long long frame = nextFrame + i;
        if (frame < start || frame >= end)
        {
            continue;
        }
        const int place = static_cast<int>(frame - start);
        double mean = 0.0;
        for (int k = 0; k < soundChannels; k++)
        {
            const double sample = gain * soundRef->getSample(place, k);
            mean += sample / soundChannels;
            if (isSpread)
            {
                mixedRef[i * deviceChannels + k] += sample;
            }
        }
        for (int k = 0; k < deviceChannels && !isSpread; k++)
        {
            if (channel == ALL_CHANNELS || channel == k)
            {
                mixedRef[i * deviceChannels + k] += mean;
            }
        }
    }
    return end > nextFrame + frames;
}

ScheduledSoundMixer::ScheduledSoundMixer(SoundDevice *inDevice)
    : device(inDevice), mutex(), voices(), playbacks(), mixed(), clock(1.0), nextFrame(0), lastTimestampFrame(-1),
      lastUnderrunCount(0), lastId(0)
{
}

ScheduledSoundMixer::~ScheduledSoundMixer()
{
    close();
    delete device;
}

bool ScheduledSoundMixer::open(int sampleRate, int channels, int framesPerPeriod)
{
    close();
    mutex.lock();
    nextFrame = 0;
    lastTimestampFrame = -1;
    lastUnderrunCount = 0;
    clock = SoundClock(sampleRate);
    // The thread of the device waits here until its real format is known
    const bool isOpen = device->open(sampleRate, channels, framesPerPeriod, this);
    if (isOpen)
    {
        clock = SoundClock(device->getSampleRate());
    }
    mutex.unlock();
    return isOpen;
}

void ScheduledSoundMixer::close()
{
    device->close();
    silence();
}

const SoundDevice *ScheduledSoundMixer::getDevice() const
{
    return device;
}

long long ScheduledSoundMixer::play(const PcmSound &sound, long long heardNanoTime, double gain, int channel)
{
    if (sound.getBitsPerSample() != 16 || sound.getSampleRate() != device->getSampleRate())
    {
        throw java::IllegalArgumentException("ScheduledSoundMixer: the sound has not the format of the device");
    }
    if (channel != ALL_CHANNELS && (channel < 0 || channel >= device->getChannels()))
    {
        throw java::IllegalArgumentException("ScheduledSoundMixer: there is no such channel");
    }
    mutex.lock();
    lastId++;
    const long long id = lastId;
    const Playback playback(id, heardNanoTime);
    remember(playback);
    voices.add(Voice(&sound, channel, gain, playback));
    mutex.unlock();
    return id;
}

// The newest playback is written over the oldest one, or over itself
void ScheduledSoundMixer::remember(const Playback &playback)
{
    const long index = static_cast<long>((playback.getId() - 1) % REMEMBERED_PLAYBACKS);
    if (index < playbacks.size())
    {
        playbacks.set(index, playback);
    }
    else
    {
        playbacks.add(playback);
    }
}

bool ScheduledSoundMixer::getPlayback(long long id, Playback &playback) const
{
    mutex.lock();
    bool isFound = false;
    for (long i = 0; i < playbacks.size() && !isFound; i++)
    {
        isFound = playbacks.get(i).getId() == id;
        if (isFound)
        {
            playback = playbacks.get(i);
        }
    }
    mutex.unlock();
    return isFound;
}

bool ScheduledSoundMixer::isIdle() const
{
    mutex.lock();
    const bool result = voices.size() == 0;
    mutex.unlock();
    return result;
}

void ScheduledSoundMixer::silence()
{
    mutex.lock();
    voices.clear();
    mutex.unlock();
}

long long ScheduledSoundMixer::getNanoTimeOf(long long frame) const
{
    mutex.lock();
    const long long result = clock.getNanoTimeOf(static_cast<double>(frame));
    mutex.unlock();
    return result;
}

long long ScheduledSoundMixer::getShortestDelay() const
{
    mutex.lock();
    const long long next = nextFrame + 2 * device->getFramesPerPeriod();
    const long long result = clock.getNanoTimeOf(static_cast<double>(next)) - java::System::nanoTime();
    mutex.unlock();
    return result > 0 ? result : 0;
}

SoundClock ScheduledSoundMixer::getClock() const
{
    mutex.lock();
    const SoundClock result = clock;
    mutex.unlock();
    return result;
}

// A device that does not tell its times is taken as one that is heard when it
// asks: its latency is then in what is measured
void ScheduledSoundMixer::updateClock(long long now)
{
    SoundTimestamp timestamp;
    if (!device->getTimestamp(timestamp))
    {
        if (nextFrame > 0)
        {
            return;
        }
        timestamp = SoundTimestamp(nextFrame, now);
    }
    // What is heard after a cut is later than the clock told
    if (device->getUnderrunCount() != lastUnderrunCount)
    {
        lastUnderrunCount = device->getUnderrunCount();
        clock = SoundClock(device->getSampleRate());
    }
    if (timestamp.getFramePosition() != lastTimestampFrame)
    {
        lastTimestampFrame = timestamp.getFramePosition();
        clock.add(timestamp);
    }
}

bool ScheduledSoundMixer::startIfItIsTime(Voice &voice, int frames, long long now)
{
    Playback &playback = voice.getPlayback();
    if (playback.isStarted())
    {
        return true;
    }
    long long first = nextFrame;
    if (playback.getRequestedNanoTime() != AS_SOON_AS_POSSIBLE)
    {
        first = static_cast<long long>(java::Math::floor(clock.getFrameAt(playback.getRequestedNanoTime()) + 0.5));
    }
    if (first >= nextFrame + frames)
    {
        return false;
    }
    const long long late = first < nextFrame ? nextFrame - first : 0;
    playback.start(first + late, now, late);
    remember(playback);
    return true;
}

void ScheduledSoundMixer::fill(short *samplesRef, int frames)
{
    const long long now = java::System::nanoTime();
    const double range = 32768.0;
    mutex.lock();
    updateClock(now);
    const int channels = device->getChannels();
    while (mixed.size() < static_cast<long>(frames) * channels)
    {
        mixed.add(0.0);
    }
    for (long i = 0; i < static_cast<long>(frames) * channels; i++)
    {
        mixed.set(i, 0.0);
    }
    for (long i = voices.size() - 1; i >= 0; i--)
    {
        Voice voice = voices.get(i);
        if (!startIfItIsTime(voice, frames, now))
        {
            continue;
        }
        if (voice.addTo(&mixed.get(0), frames, channels, nextFrame))
        {
            voices.set(i, voice);
        }
        else
        {
            voices.remove(i);
        }
    }
    for (long i = 0; i < static_cast<long>(frames) * channels; i++)
    {
        const double value = java::Math::floor(mixed.get(i) * range + 0.5);
        samplesRef[i] = static_cast<short>(java::Math::max(-range, java::Math::min(range - 1.0, value)));
    }
    nextFrame += frames;
    mutex.unlock();
}

bool ScheduledSoundMixer::isLive() const
{
    return true;
}
