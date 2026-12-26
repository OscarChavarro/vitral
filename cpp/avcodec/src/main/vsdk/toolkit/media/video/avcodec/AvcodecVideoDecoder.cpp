#include "vsdk/toolkit/media/video/avcodec/AvcodecVideoDecoder.h"

extern "C"
{
#include <libavcodec/avcodec.h>
}

#include <cstring>

#include "java/io/IOException.h"
#include "vsdk/toolkit/media/video/YuvImage.h"

AvcodecVideoDecoder::AvcodecVideoDecoder(int format) : format(format), context(nullptr), frame(nullptr), packet(nullptr)
{
    const AVCodec *codec = format == FORMAT_VP6 ? avcodec_find_decoder(AV_CODEC_ID_VP6) : nullptr;
    if (codec == nullptr)
    {
        throw java::IOException("libavcodec has no decoder of this video");
    }
    context = avcodec_alloc_context3(codec);
    frame = av_frame_alloc();
    packet = av_packet_alloc();
    bool isOpen = context != nullptr && frame != nullptr && packet != nullptr;
    if (isOpen)
    {
        // The pictures come out one by one, and the same in every processor
        context->thread_count = 1;
        context->flags |= AV_CODEC_FLAG_BITEXACT;
        context->flags2 |= AV_CODEC_FLAG2_SHOW_ALL;
        isOpen = avcodec_open2(context, codec, nullptr) >= 0;
    }
    if (!isOpen)
    {
        close();
        throw java::IOException("libavcodec does not start");
    }
}

AvcodecVideoDecoder::~AvcodecVideoDecoder()
{
    close();
}

void AvcodecVideoDecoder::close()
{
    av_packet_free(&packet);
    av_frame_free(&frame);
    avcodec_free_context(&context);
}

void AvcodecVideoDecoder::check(int status) const
{
    if (status < 0)
    {
        char text[AV_ERROR_MAX_STRING_SIZE] = {};
        av_strerror(status, text, sizeof(text));
        throw java::IOException(text);
    }
}

bool AvcodecVideoDecoder::accepts(int otherFormat) const
{
    return otherFormat == format;
}

void AvcodecVideoDecoder::decode(const unsigned char *bytesRef, int count, YuvImage *imageRef)
{
    // With the zeros that the library asks for at the end
    av_packet_unref(packet);
    check(av_new_packet(packet, count));
    std::memcpy(packet->data, bytesRef, static_cast<size_t>(count));
    check(avcodec_send_packet(context, packet));
    check(avcodec_receive_frame(context, frame));
    if (frame->format != AV_PIX_FMT_YUV420P)
    {
        throw java::IOException("The colors of this video are not of the kind 4:2:0");
    }
    imageRef->setSize(frame->width, frame->height);
    for (int plane = 0; plane < YuvImage::PLANES; plane++)
    {
        for (int row = 0; row < imageRef->getPlaneHeight(plane); row++)
        {
            imageRef->setRow(plane, row, frame->data[plane] + static_cast<long>(row) * frame->linesize[plane]);
        }
    }
    av_frame_unref(frame);
}

void AvcodecVideoDecoder::reset()
{
    avcodec_flush_buffers(context);
}
