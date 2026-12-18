#ifndef __VSDK_FAKE_SOUND_DEVICE__
#define __VSDK_FAKE_SOUND_DEVICE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

/**
A device that asks for its samples only when the test says so
*/
class FakeSoundDevice : public SoundDevice
{
  private:
    BOOLEAN working;
    SoundSource *source;
    int framesPerPeriod;

  public:
    explicit FakeSoundDevice(BOOLEAN inWorking) : working(inWorking), source(NULL), framesPerPeriod(0)
    {
    }

    virtual BOOLEAN open(long, int, int inFramesPerPeriod, SoundSource *inSource)
    {
        if (!working)
        {
            return FALSE;
        }
        source = inSource;
        framesPerPeriod = inFramesPerPeriod;
        return TRUE;
    }

    virtual void close()
    {
        source = NULL;
    }

    virtual BOOLEAN isOpen() const
    {
        return source != NULL;
    }

    virtual long getSampleRate() const
    {
        return 44100;
    }

    virtual int getChannels() const
    {
        return 2;
    }

    virtual int getFramesPerPeriod() const
    {
        return framesPerPeriod;
    }

    /**
    Asks for some periods
    */
    void play(long periods)
    {
        short *samples = new short[2 * framesPerPeriod];
        long i;
        for (i = 0; i < periods; i++)
        {
            source->fill(samples, framesPerPeriod);
        }
        delete[] samples;
    }
};

#endif
