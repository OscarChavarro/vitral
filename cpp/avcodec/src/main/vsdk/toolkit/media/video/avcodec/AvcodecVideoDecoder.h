#ifndef __VSDK_AVCODEC_VIDEO_DECODER__
#define __VSDK_AVCODEC_VIDEO_DECODER__

#include "vsdk/toolkit/media/video/VideoDecoder.h"

struct AVCodecContext;
struct AVFrame;
struct AVPacket;

/**
The pictures of a video decoded with libavcodec, the library of FFmpeg.
*/
class AvcodecVideoDecoder : public VideoDecoder
{
  private:
    int format;
    /// OWN: objects of the library; freed in the destructor.
    AVCodecContext *context;
    AVFrame *frame;
    AVPacket *packet;

    void close();
    void check(int status) const;

  public:
    /**
    A decoder of one format (`FORMAT_VP6`...). Throws java::IOException when
    the library of this computer does not have it.
    */
    explicit AvcodecVideoDecoder(int format);
    AvcodecVideoDecoder(const AvcodecVideoDecoder &) = delete;
    AvcodecVideoDecoder &operator=(const AvcodecVideoDecoder &) = delete;
    ~AvcodecVideoDecoder() override;

    bool accepts(int otherFormat) const override;
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    /// BORROW: `imageRef`: valid during the call; never deleted here.
    void decode(const unsigned char *bytesRef, int count, YuvImage *imageRef) override;
    void reset() override;
};

#endif
