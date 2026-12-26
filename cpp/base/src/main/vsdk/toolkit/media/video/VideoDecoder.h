#ifndef __VSDK_VIDEO_DECODER__
#define __VSDK_VIDEO_DECODER__

class YuvImage;

/**
A decoder of the pictures of a video, which each adapter gives with a library,
so that `base` depends on none. It takes the pictures one by one, as the file
that has them (whose format is not known here) keeps them.
*/
class VideoDecoder
{
  public:
    static constexpr int FORMAT_UNKNOWN = 0;
    /// On2 TrueMotion VP6, of the games and the web pages of 2003 to 2010
    static constexpr int FORMAT_VP6 = 1;

    virtual ~VideoDecoder();

    /**
    Whether it decodes a format (`FORMAT_VP6`...)
    */
    virtual bool accepts(int format) const = 0;

    /**
    Decodes the next picture. Throws java::IOException when the bytes are wrong
    or the first one depends on a previous picture.
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    /// BORROW: `imageRef`: valid during the call; never deleted here.
    virtual void decode(const unsigned char *bytesRef, int count, YuvImage *imageRef) = 0;

    /**
    Forgets the previous pictures, to start with another video
    */
    virtual void reset() = 0;
};

#endif
