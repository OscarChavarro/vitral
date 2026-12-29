#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/AudioStreamDecoder.h"
#include "vsdk/toolkit/media/sound/AudioStreamSource.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"

constexpr int AudioStreamSource::STEREO;
constexpr int AudioStreamSource::BLOCK_FRAMES;
constexpr int AudioStreamSource::BYTES_AT_ONCE;

AudioStreamSource::AudioStreamSource(AudioStreamDecoder *inDecoder, const AudioCompressed *inAudio)
    : decoder(inDecoder), audio(inAudio), bytesGiven(0), sampleRate(0), block(), frameCount(0), nextFrame(0),
      before(), part(0.0), step(1.0), playing(false), paused(false), muted(false)
{
    frameCount = decode();
    sampleRate = frameCount > 0 ? decoder->getSampleRate() : 0;
}

AudioStreamSource::~AudioStreamSource()
{
    delete decoder;
    delete audio;
}

int AudioStreamSource::getSampleRate() const
{
    return sampleRate;
}

void AudioStreamSource::setDeviceRate(int deviceRate)
{
    step = deviceRate > 0 && sampleRate > 0 ? static_cast<double>(sampleRate) / deviceRate : 1.0;
}

void AudioStreamSource::start()
{
    playing = sampleRate > 0;
}

bool AudioStreamSource::isPlaying() const
{
    return playing;
}

void AudioStreamSource::setPaused(bool inPaused)
{
    paused = inPaused;
}

void AudioStreamSource::setMuted(bool inMuted)
{
    muted = inMuted;
}

/**
The next frames, in stereo, and how many they are: 0 at the end. The device
calls it from its thread, where nobody would catch an exception.
*/
int AudioStreamSource::decode()
{
    const java::ArrayList<unsigned char> &bytes = audio->getData();
    int count = 0;
    try
    {
        count = decoder->read(block, BLOCK_FRAMES);
        while (count == 0 && bytesGiven < bytes.size())
        {
            const long int left = bytes.size() - bytesGiven;
            const int size = left < BYTES_AT_ONCE ? static_cast<int>(left) : BYTES_AT_ONCE;
            decoder->feed(&bytes.get(bytesGiven), size);
            bytesGiven += size;
            count = decoder->read(block, BLOCK_FRAMES);
        }
    }
    catch (const java::IOException &)
    {
        return 0;
    }
    // From the end, as both are in the same place
    for (int i = count - 1; decoder->getChannels() == 1 && i >= 0; i--)
    {
        block[STEREO * i + 1] = block[i];
        block[STEREO * i] = block[i];
    }
    return count;
}

bool AudioStreamSource::readBlock()
{
    nextFrame = 0;
    frameCount = decode();
    // A file may go on with a sound of another format, which the device does not have
    playing = frameCount > 0 && decoder->getSampleRate() == sampleRate;
    if (!playing)
    {
        frameCount = 0;
    }
    return playing;
}

bool AudioStreamSource::hasFrame()
{
    return nextFrame < frameCount || readBlock();
}

int AudioStreamSource::copy(short *samplesRef, int frames)
{
    int done = 0;
    while (done < frames && hasFrame())
    {
        const int count = java::Math::min(frames - done, frameCount - nextFrame);
        for (int i = 0; i < count * STEREO; i++)
        {
            samplesRef[STEREO * done + i] = block[STEREO * nextFrame + i];
        }
        nextFrame += count;
        done += count;
    }
    return done;
}

int AudioStreamSource::interpolate(short *samplesRef, int frames)
{
    int done = 0;
    while (done < frames && hasFrame())
    {
        for (int i = 0; i < STEREO; i++)
        {
            const double first = before[i];
            const double second = block[STEREO * nextFrame + i];
            samplesRef[STEREO * done + i] = static_cast<short>(first + (second - first) * part);
        }
        done++;
        part += step;
        while (part >= 1.0 && playing)
        {
            part -= 1.0;
            before[0] = block[STEREO * nextFrame];
            before[1] = block[STEREO * nextFrame + 1];
            nextFrame++;
            hasFrame();
        }
    }
    return done;
}

void AudioStreamSource::fill(short *samplesRef, int frames)
{
    int done = 0;
    if (playing && !paused)
    {
        done = step == 1.0 ? copy(samplesRef, frames) : interpolate(samplesRef, frames);
    }
    const int heard = muted ? 0 : done;
    SoundMixer::silence(samplesRef + heard * STEREO, (frames - heard) * STEREO);
}
