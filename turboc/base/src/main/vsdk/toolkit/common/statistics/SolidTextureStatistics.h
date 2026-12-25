#ifndef __SOLID_TEXTURE_STATISTICS__
#define __SOLID_TEXTURE_STATISTICS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

class SolidTextureStatistics {
  private:
    long callsToNoise;
    long callsToDNoise;

  public:
    SolidTextureStatistics() : callsToNoise(0L), callsToDNoise(0L) {}

    // Supports multi-thread rendering: each RenderTask binds its own
    // ProceduralNoise to its own SolidTextureStatistics instance (so noise()/
    // differentialNoise() call counters never race across threads), then
    // this reduces every task's instance into one total once all tasks have
    // joined. Mirrors Statistics(ArrayList<Statistics*>*).
    /// BORROW: `partsPerThreadRef`: valid during the call; never deleted here.
    explicit SolidTextureStatistics(
        ArrayList<SolidTextureStatistics *> *partsPerThreadRef);

    void reset() { callsToNoise = 0L; callsToDNoise = 0L; }

    long getCallsToNoise() const { return callsToNoise; }
    void setCallsToNoise(long value) { callsToNoise = value; }
    long getCallsToDNoise() const { return callsToDNoise; }
    void setCallsToDNoise(long value) { callsToDNoise = value; }
};

#endif
