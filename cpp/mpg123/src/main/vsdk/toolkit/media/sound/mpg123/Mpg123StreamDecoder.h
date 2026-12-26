#ifndef __VSDK_MPG123_STREAM_DECODER__
#define __VSDK_MPG123_STREAM_DECODER__

#include <mpg123.h>

#include "vsdk/toolkit/media/sound/AudioStreamDecoder.h"

/**
MPEG audio (MP3 and the layers I and II) decoded with libmpg123 while it is
heard, in samples of 16 bits.
*/
class Mpg123StreamDecoder : public AudioStreamDecoder
{
  private:
    /// OWN: handle of the library; closed in the destructor.
    mpg123_handle *handle;
    int sampleRate;
    int channels;

    void open();
    void throwError() const;

  public:
    /**
    With `isGapless` the silence that the encoder adds at both ends is left
    out, when the file tells how long it is (the tag of LAME); without it every
    sample is given. Throws java::IOException when the library does not start.
    */
    explicit Mpg123StreamDecoder(bool isGapless);
    Mpg123StreamDecoder(const Mpg123StreamDecoder &) = delete;
    Mpg123StreamDecoder &operator=(const Mpg123StreamDecoder &) = delete;
    ~Mpg123StreamDecoder() override;

    void feed(const unsigned char *bytesRef, int count) override;
    int read(short *samplesRef, int maximumFrames) override;
    int getSampleRate() const override;
    int getChannels() const override;
    void reset() override;
};

#endif
