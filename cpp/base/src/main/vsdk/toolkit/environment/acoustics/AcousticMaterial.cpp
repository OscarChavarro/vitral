#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/acoustics/AcousticMaterial.h"

AcousticMaterial::AcousticMaterial(const java::String &name, const java::ArrayList<double> &absorptions,
    const java::ArrayList<double> &scatterings, const java::ArrayList<double> &transmissions):
    name(name), absorptions(absorptions), scatterings(scatterings), transmissions(transmissions)
{
    if ( absorptions.isEmpty() || scatterings.size() != absorptions.size() ||
        transmissions.size() != absorptions.size() ) {
        throw java::IllegalArgumentException(java::String::format(
            "The material '%s' does not have the same bands in all its coefficients", name.c_str()));
    }
    for ( int i = 0; i < absorptions.size(); i++ ) {
        const double absorption = absorptions.get(i);
        const double scattering = scatterings.get(i);
        const double transmission = transmissions.get(i);
        const double rest = 1 - absorption - scattering - transmission*transmission;
        // Written so that a value that is not a number is refused
        if ( !(absorption >= 0 && scattering >= 0 && transmission >= 0 && rest >= 0) ) {
            throw java::IllegalArgumentException(java::String::format(
                "The material '%s' gives back more energy than it receives, or has a negative coefficient",
                name.c_str()));
        }
        reflections.add(java::Math::sqrt(rest));
    }
}
