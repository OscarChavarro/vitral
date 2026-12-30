#include "java/lang/System.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaStatus.h"

constexpr long long AlsaStatus::LARGEST_AGE;

AlsaStatus::AlsaStatus() : nanoTime(0), delayFrames(0), running(false)
{
}

bool AlsaStatus::enableTimestamps(snd_pcm_t *handleRef, snd_pcm_sw_params_t *parametersRef)
{
    snd_pcm_sw_params_set_tstamp_type(handleRef, parametersRef, SND_PCM_TSTAMP_TYPE_MONOTONIC);
    return snd_pcm_sw_params_set_tstamp_mode(handleRef, parametersRef, SND_PCM_TSTAMP_ENABLE) >= 0;
}

bool AlsaStatus::read(snd_pcm_t *handleRef)
{
    snd_pcm_status_t *status;
    snd_pcm_status_alloca(&status);
    const long long before = java::System::nanoTime();
    if (snd_pcm_status(handleRef, status) < 0)
    {
        return false;
    }
    const long long after = java::System::nanoTime();
    snd_htimestamp_t time;
    snd_pcm_status_get_htstamp(status, &time);
    nanoTime = static_cast<long long>(time.tv_sec) * 1000000000LL + time.tv_nsec;
    if (nanoTime > after || nanoTime < before - LARGEST_AGE)
    {
        nanoTime = before + (after - before) / 2;
    }
    delayFrames = snd_pcm_status_get_delay(status);
    running = snd_pcm_status_get_state(status) == SND_PCM_STATE_RUNNING;
    return true;
}

long long AlsaStatus::getNanoTime() const
{
    return nanoTime;
}

long long AlsaStatus::getDelayFrames() const
{
    return delayFrames;
}

bool AlsaStatus::isRunning() const
{
    return running;
}
