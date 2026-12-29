#ifndef __VSDK_VORBIS_AUDIO_DECODER__
#define __VSDK_VORBIS_AUDIO_DECODER__

#include "vsdk/toolkit/media/sound/AudioDecoder.h"

/**
The Ogg Vorbis files, decoded whole with libvorbis into samples of 16 bits, in
one or two channels.
*/
class VorbisAudioDecoder : public AudioDecoder
{
  public:
    bool accepts(int compressionFormat) const override;
    /// OWN (return): new object; the caller deletes it.
    PcmSound *decode(const AudioCompressed &audio) override;
};

#endif
