#include <cerrno>

#include "java/lang/System.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaStatus.h"

constexpr int AlsaSoundCaptureDevice::WAIT_MILLISECONDS;

AlsaSoundCaptureDevice::AlsaSoundCaptureDevice(const java::String &inDeviceName)
    : deviceName(inDeviceName), handle(nullptr), nextNanoTime(0)
{
}

AlsaSoundCaptureDevice::~AlsaSoundCaptureDevice()
{
    close();
}

void AlsaSoundCaptureDevice::ignoreMessage(const char *, int, const char *, int, const char *, ...)
{
}

bool AlsaSoundCaptureDevice::openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod)
{
    snd_lib_error_set_handler(ignoreMessage);
    nextNanoTime = 0;
    const int status = snd_pcm_open(&handle, deviceName.c_str(), SND_PCM_STREAM_CAPTURE, SND_PCM_NONBLOCK);
    if (status < 0)
    {
        handle = nullptr;
    }
    const bool opened = status >= 0 && setHardwareParameters(nearSampleRate, nearChannels, nearFramesPerPeriod) &&
                        setSoftwareParameters() && snd_pcm_start(handle) >= 0;
    if (!opened)
    {
        closeLine();
    }
    snd_lib_error_set_handler(nullptr);
    return opened;
}

bool AlsaSoundCaptureDevice::setHardwareParameters(int nearSampleRate, int nearChannels, int nearFramesPerPeriod)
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

bool AlsaSoundCaptureDevice::setSoftwareParameters()
{
    snd_pcm_sw_params_t *parameters;
    snd_pcm_sw_params_alloca(&parameters);
    return snd_pcm_sw_params_current(handle, parameters) >= 0 &&
           snd_pcm_sw_params_set_avail_min(handle, parameters,
                                           static_cast<snd_pcm_uframes_t>(getFramesPerPeriod())) >= 0 &&
           AlsaStatus::enableTimestamps(handle, parameters) && snd_pcm_sw_params(handle, parameters) >= 0;
}

bool AlsaSoundCaptureDevice::recover(int error, long long &nextFrame)
{
    if (snd_pcm_recover(handle, error, 1) < 0 || snd_pcm_start(handle) < 0)
    {
        return false;
    }
    const long long now = java::System::nanoTime();
    if (nextNanoTime > 0 && now > nextNanoTime)
    {
        nextFrame += (now - nextNanoTime) * getSampleRate() / 1000000000LL;
    }
    nextNanoTime = now;
    return true;
}

int AlsaSoundCaptureDevice::readFromLine(short *samplesRef, int frames, long long &nextFrame, SoundTimestamp &captured)
{
    const int ready = snd_pcm_wait(handle, WAIT_MILLISECONDS);
    if (ready == 0)
    {
        return 0;
    }
    const snd_pcm_sframes_t count =
        ready < 0 ? ready : snd_pcm_readi(handle, samplesRef, static_cast<snd_pcm_uframes_t>(frames));
    if (count == -EAGAIN)
    {
        return 0;
    }
    if (count < 0)
    {
        return recover(static_cast<int>(count), nextFrame) ? 0 : -1;
    }
    const long long end = nextFrame + count;
    AlsaStatus status;
    if (status.read(handle) && status.isRunning())
    {
        nextNanoTime = status.getNanoTime() - status.getDelayFrames() * 1000000000LL / getSampleRate();
    }
    else
    {
        nextNanoTime = java::System::nanoTime();
    }
    captured = SoundTimestamp(end, nextNanoTime);
    return static_cast<int>(count);
}

void AlsaSoundCaptureDevice::closeLine()
{
    if (handle != nullptr)
    {
        snd_pcm_close(handle);
        handle = nullptr;
    }
}
