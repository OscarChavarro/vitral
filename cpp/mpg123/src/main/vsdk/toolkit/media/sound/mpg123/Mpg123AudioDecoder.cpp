#include "vsdk/toolkit/media/sound/mpg123/Mpg123AudioDecoder.h"

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/mpg123/Mpg123StreamDecoder.h"

bool Mpg123AudioDecoder::accepts(int compressionFormat) const
{
    return compressionFormat == AudioCompressed::COMPRESSION_MP3;
}

PcmSound *Mpg123AudioDecoder::decode(const AudioCompressed &audio)
{
    static constexpr int FRAMES = 1152;
    Mpg123StreamDecoder decoder(true);
    const java::ArrayList<unsigned char> &bytes = audio.getData();
    if (bytes.size() > 0)
    {
        decoder.feed(&bytes.get(0), static_cast<int>(bytes.size()));
    }
    java::ArrayList<short> samples;
    short part[FRAMES * 2];
    for (int count = decoder.read(part, FRAMES); count > 0; count = decoder.read(part, FRAMES))
    {
        for (int i = 0; i < count * decoder.getChannels(); i++)
        {
            samples.add(part[i]);
        }
    }
    if (samples.size() == 0)
    {
        throw java::IOException("The MP3 has no sound");
    }
    return PcmSound::ofSamples(decoder.getSampleRate(), decoder.getChannels(), samples);
}
