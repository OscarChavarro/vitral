#ifndef __VSDK_ALSA_SOUND_CAPTURE_DEVICE__
#define __VSDK_ALSA_SOUND_CAPTURE_DEVICE__

#include <alsa/asoundlib.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/media/sound/BlockingSoundCaptureDevice.h"

/**
A microphone or another input of Linux through ALSA, with the same names as
`AlsaSoundDevice`
*/
class AlsaSoundCaptureDevice : public BlockingSoundCaptureDevice
{
  private:
    /// How often a wait for frames looks whether the device was closed
    static constexpr int WAIT_MILLISECONDS = 50;

    java::String deviceName;
    snd_pcm_t *handle;
    /// When the next frame was recorded, as far as the last status told; 0 before it
    long long nextNanoTime;

    bool setHardwareParameters(int nearSampleRate, int nearChannels, int nearFramesPerPeriod);
    bool setSoftwareParameters();
    /**
    Goes on after the buffer was full or the computer slept, and adds to
    `nextFrame` the frames of the time that was lost
    */
    bool recover(int error, long long &nextFrame);
    static void ignoreMessage(const char *file, int line, const char *function, int error, const char *format, ...);

  protected:
    bool openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod) override;
    int readFromLine(short *samplesRef, int frames, long long &nextFrame, SoundTimestamp &captured) override;
    void closeLine() override;

  public:
    /**
    A device by its name in ALSA: `default`, `hw:CARD=...,DEV=0`, `null`...
    */
    explicit AlsaSoundCaptureDevice(const java::String &inDeviceName);
    ~AlsaSoundCaptureDevice() override;
};

#endif
