#ifndef __VSDK_SOUND_DEVICE_DESCRIPTION__
#define __VSDK_SOUND_DEVICE_DESCRIPTION__

#include "java/lang/String.h"

/**
A device that a `SoundSystem` can open: the id that opens it, and its name for
people
*/
class SoundDeviceDescription
{
  private:
    java::String id;
    java::String name;

  public:
    SoundDeviceDescription();
    SoundDeviceDescription(const java::String &inId, const java::String &inName);
    const java::String &getId() const;
    const java::String &getName() const;
};

inline SoundDeviceDescription::SoundDeviceDescription() : id(), name()
{
}

inline SoundDeviceDescription::SoundDeviceDescription(const java::String &inId, const java::String &inName)
    : id(inId), name(inName)
{
}

inline const java::String &SoundDeviceDescription::getId() const
{
    return id;
}

inline const java::String &SoundDeviceDescription::getName() const
{
    return name;
}

#endif
