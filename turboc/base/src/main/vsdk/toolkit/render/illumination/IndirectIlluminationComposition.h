#ifndef __INDIRECT_ILLUM_COMPOSITION__
#define __INDIRECT_ILLUM_COMPOSITION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class IndirectIlluminationProvider;
class IndirectIlluminationQuery;

/**
The schemes of indirect illumination that a renderer combines: their
contributions are added in the order of the composition. An empty
composition contributes nothing.

The composition owns its providers (a copy copies them), and reading it
does not change it, so one composition can be read from many threads.
*/
class IndirectIlluminationComposition {
  private:
    /// OWN: elements deleted in `IndirectIlluminationComposition::deleteProviders`.
    ArrayList<IndirectIlluminationProvider*> providers;

    void copyProvidersFrom(const IndirectIlluminationComposition& other);
    void deleteProviders();

  public:
    IndirectIlluminationComposition();
    IndirectIlluminationComposition(const IndirectIlluminationComposition& other);
    IndirectIlluminationComposition& operator=(const IndirectIlluminationComposition& other);
    ~IndirectIlluminationComposition();

    /** Adds `provider` at the end, and takes its ownership */
    /// OWN: `provider`: ownership passes to this composition; deleted in the destructor.
    void add(IndirectIlluminationProvider* provider);
    long int size() const;
    /// BORROW (return): element of `providers`; never deleted by the caller.
    const IndirectIlluminationProvider* get(long int index) const;

    /** @return true when one of the providers carries the direct diffuse transport */
    BOOLEAN includesDirectDiffuse() const;

    /**
    @return the sum, over the providers, of their irradiance times the
    reflectance of the material that each one names
    */
    ColorRgb evaluateContribution(const IndirectIlluminationQuery& query) const;
};

#endif
