#include "SoundSystemTable.h"

#ifdef AGENT_WITH_ALSA
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundSystem.h"
#endif

/// The room of the system without hardware: ten meters, and half of the sound
static const long long LOOPBACK_DELAY = 30000000LL;
static const double LOOPBACK_GAIN = 0.5;

SoundSystemTable::SoundSystemTable() : systems()
{
#ifdef AGENT_WITH_ALSA
    systems.add(new AlsaSoundSystem());
#endif
    systems.add(new LoopbackSoundSystem(LOOPBACK_DELAY, LOOPBACK_GAIN));
}

SoundSystemTable::~SoundSystemTable()
{
    for (long i = 0; i < systems.size(); i++)
    {
        delete systems.get(i);
    }
}

int SoundSystemTable::size() const
{
    return static_cast<int>(systems.size());
}

SoundSystem *SoundSystemTable::get(int index) const
{
    return systems.get(index);
}

SoundSystem *SoundSystemTable::find(const java::String &name) const
{
    for (long i = 0; i < systems.size(); i++)
    {
        if (name.length() == 0 || systems.get(i)->getName().equals(name))
        {
            return systems.get(i);
        }
    }
    return nullptr;
}
