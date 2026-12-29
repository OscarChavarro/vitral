#include "vsdk/toolkit/media/sound/vorbis/VorbisAudioDecoder.h"

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/vorbis/VorbisStreamDecoder.h"

bool VorbisAudioDecoder::accepts(int compressionFormat) const
{
    return compressionFormat == AudioCompressed::COMPRESSION_OGG_VORBIS;
}

PcmSound *VorbisAudioDecoder::decode(const AudioCompressed &audio)
{
    static constexpr int FRAMES = 1024;
    VorbisStreamDecoder decoder;
    const java::ArrayList<unsigned char> &bytes = audio.getData();
    if (bytes.size() > 0)
    {
        decoder.feed(&bytes.get(0), static_cast<int>(bytes.size()));
    }
    int sampleRate = 0;
    int channels = 0;
    java::ArrayList<short> samples;
    short part[FRAMES * 2];
    for (int count = decoder.read(part, FRAMES); count > 0; count = decoder.read(part, FRAMES))
    {
        if (samples.size() == 0)
        {
            sampleRate = decoder.getSampleRate();
            channels = decoder.getChannels();
        }
        else if (sampleRate != decoder.getSampleRate() || channels != decoder.getChannels())
        {
            throw java::IOException("The Ogg Vorbis file has sounds of several formats");
        }
        for (int i = 0; i < count * channels; i++)
        {
            samples.add(part[i]);
        }
    }
    if (samples.size() == 0)
    {
        throw java::IOException("The Ogg Vorbis file has no sound");
    }
    return PcmSound::ofSamples(sampleRate, channels, samples);
}
