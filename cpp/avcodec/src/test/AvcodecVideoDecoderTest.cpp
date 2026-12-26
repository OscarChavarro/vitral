#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "vsdk/toolkit/media/video/YuvImage.h"
#include "vsdk/toolkit/media/video/avcodec/AvcodecVideoDecoder.h"

// There is no free encoder of VP6, so no picture is decoded here

TEST(AvcodecVideoDecoderTest, acceptsOnlyItsFormat)
{
    const AvcodecVideoDecoder decoder(VideoDecoder::FORMAT_VP6);

    EXPECT_TRUE(decoder.accepts(VideoDecoder::FORMAT_VP6));
    EXPECT_FALSE(decoder.accepts(VideoDecoder::FORMAT_UNKNOWN));
    EXPECT_THROW(AvcodecVideoDecoder other(VideoDecoder::FORMAT_UNKNOWN), java::IOException);
}

TEST(AvcodecVideoDecoderTest, aPictureThatNeedsAPreviousOneIsAnError)
{
    AvcodecVideoDecoder decoder(VideoDecoder::FORMAT_VP6);
    YuvImage image;
    // The first bit tells that it only has the changes
    const unsigned char bytes[] = {0x80, 0, 0, 0, 0, 0, 0, 0};

    EXPECT_THROW(decoder.decode(bytes, sizeof(bytes), &image), java::IOException);
    decoder.reset();
    EXPECT_THROW(decoder.decode(bytes, sizeof(bytes), &image), java::IOException);
}
