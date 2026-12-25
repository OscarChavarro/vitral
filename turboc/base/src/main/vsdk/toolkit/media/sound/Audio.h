#ifndef __VSDK_AUDIO__
#define __VSDK_AUDIO__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/MediaEntity.h"

/**
What every digitized sound of the toolkit has, as `Image` is for the images:
a sample rate, a number of channels and a length in frames, a frame being one
sample of each channel. The channels are the tracks of the sound: one for a
mono sound, two for a stereo one (left and right), and as many as needed for
the sounds of several tracks.

C++ port of Java's `vsdk.toolkit.media.sound.Audio`.
C++ port note: this port has no compressed sounds (`AudioCompressed`), only
`PcmSound`.
*/
class Audio : public MediaEntity
{
  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    Frames per second
    */
    virtual long getSampleRate() const = 0;
    virtual long getChannels() const = 0;
    virtual long getFrameCount() const = 0;

    /**
    The length in seconds, 0 when the sample rate is not known
    */
    double getDuration() const;

    /**
    The channels in words: mono, stereo or their number
    */
    static String nameOfChannels(long channels);
};

#endif
