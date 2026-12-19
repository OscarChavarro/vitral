#ifndef __VSDK_SAMPLED_INSTRUMENT__
#define __VSDK_SAMPLED_INSTRUMENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"

/**
An instrument made of recorded sounds, one for each part of the keyboard: a patch of the Gravis UltraSound, for example.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledInstrument`.
*/
class SampledInstrument
{
  private:
    String name;
    ArrayList<SampledRegion> regions;

  public:
    /**
    @param inRegions at least one
    */
    SampledInstrument(const String &inName, const ArrayList<SampledRegion> &inRegions);

    const String &getName() const;

    long getRegionCount() const;

    const SampledRegion &getRegion(long index) const;

    /**
    The region of a key: the first one with its pitch, or else the one whose own pitch is the nearest
    */
    const SampledRegion &getRegionOfKey(int key) const;

    int getRegionIndexOfKey(int key) const;
};

inline const String &SampledInstrument::getName() const
{
    return name;
}

#endif
