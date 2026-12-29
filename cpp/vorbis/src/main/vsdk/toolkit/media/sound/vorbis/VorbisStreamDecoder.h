#ifndef __VSDK_VORBIS_STREAM_DECODER__
#define __VSDK_VORBIS_STREAM_DECODER__

#include <ogg/ogg.h>
#include <vorbis/codec.h>

#include "vsdk/toolkit/media/sound/AudioStreamDecoder.h"

/**
Ogg Vorbis decoded with libvorbis while it is heard, in samples of 16 bits and
one or two channels. The samples are the ones that libvorbisfile gives.

A file may have several sounds, one after the other, each one with its own
format: a call to `read` gives frames of only one of them. The streams of the
file that are not Vorbis, as the pictures of a video, are left out.
*/
class VorbisStreamDecoder : public AudioStreamDecoder
{
  private:
    static constexpr int MAXIMUM_CHANNELS = 2;
    static constexpr int HEADER_PACKETS = 3;

    ogg_sync_state sync;
    /// Whether a page was found: before it, bytes that are not of Ogg are an error
    bool hasPages;
    /// The next ones have a value only with `hasStream`
    bool hasStream;
    ogg_stream_state stream;
    vorbis_info info;
    vorbis_comment comment;
    int headerPackets;
    /// The next ones have a value only after the packets of the header (`isReady`)
    vorbis_dsp_state synthesis;
    vorbis_block block;

    bool isReady() const;
    void openStream(ogg_page &page);
    void closeStream();
    void readHeader(ogg_packet &packet);
    /// Whether there was one more
    bool readPacket();
    bool readPage();
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    int writeFrames(short *samplesRef, int maximumFrames);

  public:
    VorbisStreamDecoder();
    VorbisStreamDecoder(const VorbisStreamDecoder &) = delete;
    VorbisStreamDecoder &operator=(const VorbisStreamDecoder &) = delete;
    ~VorbisStreamDecoder() override;

    void feed(const unsigned char *bytesRef, int count) override;

    /**
    As in the interface. It throws java::IOException when the bytes are not Ogg
    Vorbis, when it has more than two channels and when a part of the sound is
    missing; after that last one, the next call goes on with what follows.
    */
    int read(short *samplesRef, int maximumFrames) override;
    int getSampleRate() const override;
    int getChannels() const override;
    void reset() override;
};

#endif
