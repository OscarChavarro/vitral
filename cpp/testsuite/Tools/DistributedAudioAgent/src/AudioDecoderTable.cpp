#include "AudioDecoderTable.h"

#include "java/io/IOException.h"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/AudioDecoder.h"

#ifdef AGENT_WITH_MPG123
#include "vsdk/toolkit/media/sound/mpg123/Mpg123AudioDecoder.h"
#endif
#ifdef AGENT_WITH_VORBIS
#include "vsdk/toolkit/media/sound/vorbis/VorbisAudioDecoder.h"
#endif

AudioDecoderTable::AudioDecoderTable() : decoders()
{
#ifdef AGENT_WITH_MPG123
    decoders.add(new Mpg123AudioDecoder());
#endif
#ifdef AGENT_WITH_VORBIS
    decoders.add(new VorbisAudioDecoder());
#endif
}

AudioDecoderTable::~AudioDecoderTable()
{
    for (long i = 0; i < decoders.size(); i++)
    {
        delete decoders.get(i);
    }
}

PcmSound *AudioDecoderTable::decode(const AudioCompressed &audio) const
{
    for (long i = 0; i < decoders.size(); i++)
    {
        if (decoders.get(i)->accepts(audio.getCompressionFormat()))
        {
            return audio.decompress(*decoders.get(i));
        }
    }
    throw java::IOException("this build of the agent has no decoder for the format of the file");
}
