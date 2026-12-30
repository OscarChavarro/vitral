#ifndef __SOUND_SYSTEM_TABLE__
#define __SOUND_SYSTEM_TABLE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/LoopbackSoundSystem.h"

/**
The sound systems that this build of the agent has: the ones of the modules that
CMake found, and at the end the one without hardware
*/
class SoundSystemTable
{
  private:
    /// OWN: elements deleted in the destructor.
    java::ArrayList<SoundSystem *> systems;

    SoundSystemTable(const SoundSystemTable &other);
    SoundSystemTable &operator=(const SoundSystemTable &other);

  public:
    SoundSystemTable();
    ~SoundSystemTable();
    int size() const;
    /// BORROW (return): element of this table; never deleted by the caller.
    SoundSystem *get(int index) const;

    /**
    @param name name of a system, or an empty text for the first one
    @return null when there is no such system
    */
    /// BORROW (return): element of this table, or null; never deleted by the caller.
    SoundSystem *find(const java::String &name) const;
};

#endif
