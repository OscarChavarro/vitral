#ifndef __VSDK_MPG123_AUDIO_DECODER__
#define __VSDK_MPG123_AUDIO_DECODER__

#include "vsdk/toolkit/media/sound/AudioDecoder.h"

/**
The MP3 files, decoded whole with libmpg123 into samples of 16 bits, without
the silence that the encoder adds at both ends.
*/
class Mpg123AudioDecoder : public AudioDecoder
{
  public:
    bool accepts(int compressionFormat) const override;
    /// OWN (return): new object; the caller deletes it.
    PcmSound *decode(const AudioCompressed &audio) override;
};

#endif
