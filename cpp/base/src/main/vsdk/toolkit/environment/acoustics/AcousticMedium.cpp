#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/acoustics/AcousticMedium.h"

constexpr double AcousticMedium::REFERENCE_PRESSURE;

AcousticMedium::AcousticMedium(double speedOfSound, double density): speedOfSound(speedOfSound), density(density)
{
    if ( !(speedOfSound > 0) || !(density > 0) ) {
        throw java::IllegalArgumentException("The speed of sound and the density have to be positive");
    }
}

double
AcousticMedium::getPressureOf(double power, double distance) const
{
    const double intensity = power/(4*java::Math::PI*distance*distance);
    return java::Math::sqrt(intensity*density*speedOfSound);
}

double
AcousticMedium::getLevelOf(double pressure)
{
    return 20*java::Math::log10(pressure/REFERENCE_PRESSURE);
}
