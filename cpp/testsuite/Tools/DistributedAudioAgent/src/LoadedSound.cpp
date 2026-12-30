#include "LoadedSound.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

LoadedSound::LoadedSound(const java::String &inName, PcmSound *inSound) : name(inName), sound(inSound)
{
}

LoadedSound::~LoadedSound()
{
    delete sound;
}

const java::String &LoadedSound::getName() const
{
    return name;
}

const PcmSound &LoadedSound::getSound() const
{
    return *sound;
}

java::ArrayList<float> LoadedSound::getMix() const
{
    java::ArrayList<float> mix;
    for (int i = 0; i < sound->getFrameCount(); i++)
    {
        float sum = 0.0f;
        for (int k = 0; k < sound->getChannels(); k++)
        {
            sum += sound->getSample(i, k);
        }
        mix.add(sum / static_cast<float>(sound->getChannels()));
    }
    return mix;
}

double LoadedSound::getPeak() const
{
    double peak = 0.0;
    const java::ArrayList<float> mix = getMix();
    for (long i = 0; i < mix.size(); i++)
    {
        peak = java::Math::max(peak, static_cast<double>(java::Math::abs(mix.get(i))));
    }
    return peak;
}

long long LoadedSound::getAttackDelay() const
{
    const double level = getPeak() / 10.0;
    const java::ArrayList<float> mix = getMix();
    long first = 0;
    while (first < mix.size() && java::Math::abs(mix.get(first)) < level)
    {
        first++;
    }
    return first * 1000000000LL / sound->getSampleRate();
}
