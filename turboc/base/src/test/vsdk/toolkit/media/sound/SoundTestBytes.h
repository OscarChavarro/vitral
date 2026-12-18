#ifndef __VSDK_SOUND_TEST_BYTES__
#define __VSDK_SOUND_TEST_BYTES__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/PcmSound.h"

/**
The sounds of the tests, made of the bytes of an array.
*/
class SoundTestBytes
{
  public:
    static PcmSound soundOf(long rate, long channels, long bits, const unsigned char *values, int count)
    {
        ArrayList<unsigned char> bytes;
        int i;
        for (i = 0; i < count; i++)
        {
            bytes.add(values[i]);
        }
        return PcmSound(rate, channels, bits, bytes);
    }
};

#endif
