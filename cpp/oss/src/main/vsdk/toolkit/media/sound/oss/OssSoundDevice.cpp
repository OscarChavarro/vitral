#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <unistd.h>

#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/oss/OssSoundDevice.h"

constexpr int OssSoundDevice::BYTES_OF_SAMPLE;
constexpr int OssSoundDevice::STEREO;
constexpr int OssSoundDevice::WAIT_MILLISECONDS;

OssSoundDevice::OssSoundDevice() : deviceName("/dev/dsp"), descriptor(-1)
{
    const char *chosen = std::getenv("AUDIODEV");
    if (chosen != nullptr && chosen[0] != '\0')
    {
        deviceName = chosen;
    }
}

OssSoundDevice::OssSoundDevice(const java::String &inDeviceName) : deviceName(inDeviceName), descriptor(-1)
{
}

OssSoundDevice::~OssSoundDevice()
{
    close();
}

bool OssSoundDevice::openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod)
{
    descriptor = ::open(deviceName.c_str(), O_WRONLY | O_NONBLOCK);
    if (descriptor < 0)
    {
        return false;
    }
    if (!configure(nearSampleRate, nearChannels, nearFramesPerPeriod))
    {
        closeLine();
        return false;
    }
    return true;
}

/**
OSS takes the size of the fragments, a power of two, before the format: it is
computed as if a mono sound was going to be played in stereo, as most of the
cards do. The device may have more fragments than the ones asked for, so the
period is the part of its whole buffer.
*/
bool OssSoundDevice::configure(int nearSampleRate, int nearChannels, int nearFramesPerPeriod)
{
    const int nearBytes = nearFramesPerPeriod * java::Math::max(nearChannels, STEREO) * BYTES_OF_SAMPLE;
    int fragmentBits = 0;
    while ((1 << fragmentBits) < nearBytes)
    {
        fragmentBits++;
    }
    int fragment = (BUFFERED_PERIODS << 16) | fragmentBits;
    int format = AFMT_S16_NE;
    int channels = nearChannels;
    int sampleRate = nearSampleRate;
    audio_buf_info space;
    if (::ioctl(descriptor, SNDCTL_DSP_SETFRAGMENT, &fragment) < 0 ||
        ::ioctl(descriptor, SNDCTL_DSP_SETFMT, &format) < 0 || format != AFMT_S16_NE ||
        ::ioctl(descriptor, SNDCTL_DSP_CHANNELS, &channels) < 0 || channels < 1 ||
        ::ioctl(descriptor, SNDCTL_DSP_SPEED, &sampleRate) < 0 || sampleRate < 1 ||
        ::ioctl(descriptor, SNDCTL_DSP_GETOSPACE, &space) < 0)
    {
        return false;
    }
    const int bufferBytes = space.fragstotal * space.fragsize;
    setFormat(sampleRate, channels,
              java::Math::max(1, bufferBytes / (BUFFERED_PERIODS * channels * BYTES_OF_SAMPLE)));
    return true;
}

bool OssSoundDevice::writeToLine(const short *samples, int frames)
{
    const char *bytes = reinterpret_cast<const char *>(samples);
    const int size = frames * getChannels() * BYTES_OF_SAMPLE;
    int written = 0;
    while (written < size && isOpen())
    {
        const ssize_t count = ::write(descriptor, bytes + written, static_cast<size_t>(size - written));
        if (count > 0)
        {
            written += static_cast<int>(count);
        }
        else if (count == 0 || errno == EAGAIN)
        {
            pollfd room;
            room.fd = descriptor;
            room.events = POLLOUT;
            room.revents = 0;
            ::poll(&room, 1, WAIT_MILLISECONDS);
        }
        else if (errno != EINTR)
        {
            return false;
        }
    }
    return true;
}

/**
The card goes on with the frames still in its buffer after the file is closed:
the end of a sound is heard also when there is more delay behind the card
*/
void OssSoundDevice::closeLine()
{
    if (descriptor >= 0)
    {
        ::close(descriptor);
        descriptor = -1;
    }
}

SoundDevice *NativeSoundDevice::create()
{
    return new OssSoundDevice();
}
