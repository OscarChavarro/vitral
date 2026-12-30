#include <cerrno>
#include <cstdlib>

#include "java/lang/Thread.h"
#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundDevice.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaStatus.h"

AlsaSoundDevice::AlsaSoundDevice() : deviceName("default"), handle(nullptr)
{
    const char *chosen = std::getenv("AUDIODEV");
    if (chosen != nullptr && chosen[0] != '\0')
    {
        deviceName = chosen;
    }
}

AlsaSoundDevice::AlsaSoundDevice(const java::String &inDeviceName) : deviceName(inDeviceName), handle(nullptr)
{
}

AlsaSoundDevice::~AlsaSoundDevice()
{
    close();
}

// libasound writes its problems to the standard error; a program without a
// sound card goes on, and knows it from `open`
void AlsaSoundDevice::ignoreMessage(const char *, int, const char *, int, const char *, ...)
{
}

bool AlsaSoundDevice::openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod)
{
    snd_lib_error_set_handler(ignoreMessage);
    const int status = snd_pcm_open(&handle, deviceName.c_str(), SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK);
    if (status < 0)
    {
        handle = nullptr;
    }
    const bool opened = status >= 0 && setHardwareParameters(nearSampleRate, nearChannels, nearFramesPerPeriod) &&
                        setSoftwareParameters() && snd_pcm_nonblock(handle, 0) >= 0;
    if (!opened)
    {
        closeLine();
    }
    snd_lib_error_set_handler(nullptr);
    return opened;
}

bool AlsaSoundDevice::setHardwareParameters(int nearSampleRate, int nearChannels, int nearFramesPerPeriod)
{
    snd_pcm_hw_params_t *parameters;
    snd_pcm_hw_params_alloca(&parameters);
    unsigned int sampleRate = static_cast<unsigned int>(nearSampleRate);
    unsigned int channels = static_cast<unsigned int>(nearChannels);
    unsigned int periods = BUFFERED_PERIODS;
    snd_pcm_uframes_t frames = static_cast<snd_pcm_uframes_t>(nearFramesPerPeriod);
    if (snd_pcm_hw_params_any(handle, parameters) < 0 ||
        snd_pcm_hw_params_set_access(handle, parameters, SND_PCM_ACCESS_RW_INTERLEAVED) < 0 ||
        snd_pcm_hw_params_set_format(handle, parameters, SND_PCM_FORMAT_S16) < 0 ||
        snd_pcm_hw_params_set_channels_near(handle, parameters, &channels) < 0 ||
        snd_pcm_hw_params_set_rate_near(handle, parameters, &sampleRate, nullptr) < 0 ||
        snd_pcm_hw_params_set_period_size_near(handle, parameters, &frames, nullptr) < 0 ||
        snd_pcm_hw_params_set_periods_near(handle, parameters, &periods, nullptr) < 0 ||
        snd_pcm_hw_params(handle, parameters) < 0)
    {
        return false;
    }
    setFormat(static_cast<int>(sampleRate), static_cast<int>(channels), static_cast<int>(frames));
    return true;
}

bool AlsaSoundDevice::setSoftwareParameters()
{
    snd_pcm_sw_params_t *parameters;
    snd_pcm_sw_params_alloca(&parameters);
    return snd_pcm_sw_params_current(handle, parameters) >= 0 &&
           snd_pcm_sw_params_set_avail_min(handle, parameters,
                                           static_cast<snd_pcm_uframes_t>(getFramesPerPeriod())) >= 0 &&
           snd_pcm_sw_params_set_start_threshold(handle, parameters, 1) >= 0 &&
           AlsaStatus::enableTimestamps(handle, parameters) &&
           snd_pcm_sw_params(handle, parameters) >= 0;
}

bool AlsaSoundDevice::writeToLine(const short *samples, int frames)
{
    int written = 0;
    while (written < frames && isOpen())
    {
        const snd_pcm_sframes_t status = snd_pcm_writei(handle, samples + written * getChannels(),
                                                        static_cast<snd_pcm_uframes_t>(frames - written));
        if (status >= 0)
        {
            written += static_cast<int>(status);
        }
        else if (status == -EAGAIN)
        {
            java::Thread::sleep(1);
        }
        else
        {
            if (status == -EPIPE)
            {
                countUnderrun();
            }
            if (snd_pcm_recover(handle, static_cast<int>(status), 1) < 0)
            {
                return false;
            }
        }
    }
    return true;
}

// The frames before the next one are the ones that wait in the buffer and in
// the card
bool AlsaSoundDevice::readLineTime(long long &nanoTime)
{
    AlsaStatus status;
    if (!status.read(handle) || !status.isRunning())
    {
        return false;
    }
    nanoTime = status.getNanoTime() + status.getDelayFrames() * 1000000000LL / getSampleRate();
    return true;
}

// The frames still in the buffer are dropped by snd_pcm_close: snd_pcm_drop
// may hang in the plug-ins of the sound servers
void AlsaSoundDevice::closeLine()
{
    if (handle != nullptr)
    {
        snd_pcm_close(handle);
        handle = nullptr;
    }
}

// The device null takes every sample at once, and so does file, which writes
// them in a file, over null (`file:FILE=a.raw,FORMAT=raw`)
bool AlsaSoundDevice::waitsWhenFull() const
{
    if (handle == nullptr)
    {
        return true;
    }
    const snd_pcm_type_t type = snd_pcm_type(handle);
    return type != SND_PCM_TYPE_NULL && type != SND_PCM_TYPE_FILE;
}

SoundDevice *NativeSoundDevice::create()
{
    return new AlsaSoundDevice();
}
