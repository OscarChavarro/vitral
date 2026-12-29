#include "vsdk/toolkit/media/sound/vorbis/VorbisStreamDecoder.h"

#include <cmath>
#include <cstring>

#include "java/io/IOException.h"

constexpr int VorbisStreamDecoder::MAXIMUM_CHANNELS;
constexpr int VorbisStreamDecoder::HEADER_PACKETS;

VorbisStreamDecoder::VorbisStreamDecoder()
    : sync(), hasPages(false), hasStream(false), stream(), info(), comment(), headerPackets(0), synthesis(), block()
{
    ogg_sync_init(&sync);
}

VorbisStreamDecoder::~VorbisStreamDecoder()
{
    closeStream();
    ogg_sync_clear(&sync);
}

bool VorbisStreamDecoder::isReady() const
{
    return hasStream && headerPackets == HEADER_PACKETS;
}

void VorbisStreamDecoder::closeStream()
{
    if (isReady())
    {
        vorbis_block_clear(&block);
        vorbis_dsp_clear(&synthesis);
    }
    if (hasStream)
    {
        vorbis_comment_clear(&comment);
        vorbis_info_clear(&info);
        ogg_stream_clear(&stream);
    }
    hasStream = false;
    headerPackets = 0;
}

void VorbisStreamDecoder::reset()
{
    closeStream();
    ogg_sync_reset(&sync);
    hasPages = false;
}

void VorbisStreamDecoder::feed(const unsigned char *bytesRef, int count)
{
    if (count <= 0)
    {
        return;
    }
    /// BORROW: buffer of `sync`; valid until the next call with it; never deleted here.
    char *bufferRef = ogg_sync_buffer(&sync, count);
    if (bufferRef == nullptr)
    {
        throw java::IOException("VorbisStreamDecoder: there is no memory for the sound");
    }
    std::memcpy(bufferRef, bytesRef, static_cast<size_t>(count));
    ogg_sync_wrote(&sync, count);
}

/// The first page of a stream has only its first packet
void VorbisStreamDecoder::openStream(ogg_page &page)
{
    closeStream();
    ogg_stream_init(&stream, ogg_page_serialno(&page));
    ogg_packet packet;
    if (ogg_stream_pagein(&stream, &page) != 0 || ogg_stream_packetout(&stream, &packet) != 1 ||
        vorbis_synthesis_idheader(&packet) == 0)
    {
        ogg_stream_clear(&stream);
        return;
    }
    vorbis_info_init(&info);
    vorbis_comment_init(&comment);
    hasStream = true;
    readHeader(packet);
}

void VorbisStreamDecoder::readHeader(ogg_packet &packet)
{
    if (vorbis_synthesis_headerin(&info, &comment, &packet) != 0)
    {
        throw java::IOException("VorbisStreamDecoder: the header is wrong");
    }
    if (info.channels > MAXIMUM_CHANNELS)
    {
        throw java::IOException("VorbisStreamDecoder: the sound has more than two channels");
    }
    if (headerPackets + 1 == HEADER_PACKETS)
    {
        if (vorbis_synthesis_init(&synthesis, &info) != 0)
        {
            vorbis_dsp_clear(&synthesis);
            throw java::IOException("VorbisStreamDecoder: the header is wrong");
        }
        vorbis_block_init(&synthesis, &block);
    }
    headerPackets++;
}

bool VorbisStreamDecoder::readPacket()
{
    if (!hasStream)
    {
        return false;
    }
    ogg_packet packet;
    const int status = ogg_stream_packetout(&stream, &packet);
    if (status < 0)
    {
        throw java::IOException("VorbisStreamDecoder: a part of the sound is missing");
    }
    if (status == 0)
    {
        return false;
    }
    if (!isReady())
    {
        readHeader(packet);
    }
    else if (vorbis_synthesis(&block, &packet) == 0)
    {
        // The packets that are not of sound are left out
        vorbis_synthesis_blockin(&synthesis, &block);
    }
    return true;
}

bool VorbisStreamDecoder::readPage()
{
    ogg_page page;
    const int status = ogg_sync_pageout(&sync, &page);
    if (status == 0)
    {
        return false;
    }
    if (status < 0)
    {
        if (!hasPages)
        {
            throw java::IOException("VorbisStreamDecoder: the bytes are not Ogg");
        }
        // If the bytes that were left out had a page, its packets are missing
        return true;
    }
    hasPages = true;
    if (ogg_page_bos(&page) != 0)
    {
        // All the streams of a sound start before the rest of the first one
        if (!hasStream || isReady())
        {
            openStream(page);
        }
    }
    else if (!hasStream)
    {
        throw java::IOException("VorbisStreamDecoder: the Ogg file has no Vorbis sound");
    }
    else if (ogg_page_serialno(&page) == stream.serialno)
    {
        ogg_stream_pagein(&stream, &page);
    }
    return true;
}

int VorbisStreamDecoder::writeFrames(short *samplesRef, int maximumFrames)
{
    /// BORROW: samples of `synthesis`, one list for each channel; valid until the next call with it;
    /// never deleted here.
    float **channelsRef = nullptr;
    const int available = vorbis_synthesis_pcmout(&synthesis, &channelsRef);
    const int count = available < maximumFrames ? available : maximumFrames;
    for (int channel = 0; channel < info.channels; channel++)
    {
        for (int i = 0; i < count; i++)
        {
            const long value = std::lrint(channelsRef[channel][i] * 32768.0F);
            samplesRef[i * info.channels + channel] =
                static_cast<short>(value > 32767 ? 32767 : (value < -32768 ? -32768 : value));
        }
    }
    vorbis_synthesis_read(&synthesis, count);
    return count;
}

int VorbisStreamDecoder::read(short *samplesRef, int maximumFrames)
{
    if (maximumFrames <= 0)
    {
        return 0;
    }
    for (;;)
    {
        const int count = isReady() ? writeFrames(samplesRef, maximumFrames) : 0;
        if (count > 0)
        {
            return count;
        }
        if (!readPacket() && !readPage())
        {
            return 0;
        }
    }
}

int VorbisStreamDecoder::getSampleRate() const
{
    return isReady() ? static_cast<int>(info.rate) : 0;
}

int VorbisStreamDecoder::getChannels() const
{
    return isReady() ? info.channels : 0;
}
