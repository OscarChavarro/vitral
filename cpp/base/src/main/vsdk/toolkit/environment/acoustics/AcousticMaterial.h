#ifndef __ACOUSTIC_MATERIAL__
#define __ACOUSTIC_MATERIAL__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

/**
What a surface does to the sound that arrives to it, in each band of frequencies. It
has nothing to do with how the surface looks.
Immutable.
*/
class AcousticMaterial final {
  private:
    java::String name;
    java::ArrayList<double> absorptions;
    java::ArrayList<double> scatterings;
    java::ArrayList<double> transmissions;
    java::ArrayList<double> reflections;

  public:
    // Only used by ArrayList
    AcousticMaterial() {}
    /**
    @param absorptions for each band, the part of the energy that is lost
    @param scatterings for each band, the part of the energy that goes back in other directions
    @param transmissions for each band, the factor of the pressure that goes through
    @throws IllegalArgumentException if the lists have other sizes, a value is not from 0 to 1, or a band
    gives back more energy than it receives
    */
    AcousticMaterial(const java::String &name, const java::ArrayList<double> &absorptions,
        const java::ArrayList<double> &scatterings, const java::ArrayList<double> &transmissions);

    const java::String &getName() const { return name; }
    int getBandCount() const { return (int)absorptions.size(); }
    /** Of the energy */
    double getAbsorption(int band) const { return absorptions.get(band); }
    /** Of the energy */
    double getScattering(int band) const { return scatterings.get(band); }
    /** The factor of the pressure of what goes through */
    double getTransmission(int band) const { return transmissions.get(band); }
    /** The factor of the pressure of what is reflected as in a mirror: all the energy that is left */
    double getReflection(int band) const { return reflections.get(band); }
};

#endif
