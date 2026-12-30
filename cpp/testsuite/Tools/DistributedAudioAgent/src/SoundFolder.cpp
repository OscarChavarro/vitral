#include "SoundFolder.h"

#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/AudioCompressedPersistence.h"
#include "vsdk/toolkit/io/sound/WavPersistence.h"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

static PcmSound *
readFile(FilePersistenceElement &in, bool isWave, const AudioDecoderTable &decoders)
{
    long size = 0;
    in.length(&size);
    if (isWave)
    {
        PcmSound *sound = WavPersistence::importWav(in, static_cast<int>(size));
        if (sound == nullptr)
        {
            throw java::IOException("the wave file is not of PCM samples");
        }
        return sound;
    }
    const AudioCompressed *audio = AudioCompressedPersistence::importAudio(in, static_cast<int>(size));
    PcmSound *sound = nullptr;
    try
    {
        sound = decoders.decode(*audio);
    }
    catch (const java::IOException &)
    {
        delete audio;
        throw;
    }
    delete audio;
    return sound;
}

SoundFolder::SoundFolder(const java::String &inRoot) : root(inRoot), decoders()
{
}

bool SoundFolder::isInside(const java::String &name)
{
    const java::String path = java::String("/") + name + "/";
    return name.length() > 0 && !name.startsWith("/") && path.indexOf("/../") < 0;
}

PcmSound *SoundFolder::read(const java::String &name, double start, double duration) const
{
    if (root.length() == 0 || !isInside(name))
    {
        throw java::IOException("the file is not in the sound folder of the agent");
    }
    const java::String path = root + "/" + name;
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        throw java::IOException(java::String("can not open ") + name);
    }
    PcmSound *whole = nullptr;
    try
    {
        whole = readFile(*in, name.toLowerCase().endsWith(".wav"), decoders);
    }
    catch (const java::IOException &)
    {
        delete in;
        throw;
    }
    in->close();
    delete in;

    const int channels = whole->getChannels();
    const double rate = whole->getSampleRate();
    const double total = whole->getFrameCount();
    const double first = java::Math::min(total, java::Math::floor(java::Math::max(0.0, start) * rate + 0.5));
    const double end = duration > 0.0 ? java::Math::min(total, first + java::Math::floor(duration * rate + 0.5)) : total;
    java::ArrayList<short> samples;
    for (int i = static_cast<int>(first); i < static_cast<int>(end); i++)
    {
        for (int k = 0; k < channels; k++)
        {
            const double value = java::Math::floor(whole->getSample(i, k) * 32768.0 + 0.5);
            samples.add(static_cast<short>(java::Math::max(-32768.0, java::Math::min(32767.0, value))));
        }
    }
    PcmSound *part = PcmSound::ofSamples(whole->getSampleRate(), channels, samples);
    delete whole;
    return part;
}
