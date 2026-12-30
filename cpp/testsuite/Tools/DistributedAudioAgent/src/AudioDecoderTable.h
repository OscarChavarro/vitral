#ifndef __AUDIO_DECODER_TABLE__
#define __AUDIO_DECODER_TABLE__

#include "java/util/ArrayList.txx"

class AudioCompressed;
class AudioDecoder;
class PcmSound;

/**
The decoders of compressed sounds that this build of the agent has
*/
class AudioDecoderTable
{
  private:
    /// OWN: elements deleted in the destructor.
    java::ArrayList<AudioDecoder *> decoders;

    AudioDecoderTable(const AudioDecoderTable &other);
    AudioDecoderTable &operator=(const AudioDecoderTable &other);

  public:
    AudioDecoderTable();
    ~AudioDecoderTable();

    /**
    Throws java::IOException when the sound is wrong or this build has no
    decoder for it
    */
    /// OWN (return): new object; the caller deletes it.
    PcmSound *decode(const AudioCompressed &audio) const;
};

#endif
