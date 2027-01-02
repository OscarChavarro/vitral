#ifndef __ACOUSTIC_MEDIUM__
#define __ACOUSTIC_MEDIUM__

/**
The air where the sound goes. The pressure of a point source falls as the
distance, and its intensity as the square of it.
Immutable.
*/
class AcousticMedium final {
  private:
    double speedOfSound;
    double density;

  public:
    /** In pascals: the level of 0 dB */
    static constexpr double REFERENCE_PRESSURE = 20.0e-6;

    /** Air at 20 degrees Celsius */
    AcousticMedium(): speedOfSound(343), density(1.204) {}
    /**
    @param speedOfSound in meters per second
    @param density in kilograms per cubic meter
    @throws IllegalArgumentException if one of them is not positive
    */
    AcousticMedium(double speedOfSound, double density);

    double getSpeedOfSound() const { return speedOfSound; }
    double getDensity() const { return density; }

    /** The effective (RMS) pressure, in pascals, of a source of a power in watts, equal in all directions */
    double getPressureOf(double power, double distance) const;
    /** The sound pressure level, in dB, of an effective pressure in pascals; minus infinity for 0 */
    static double getLevelOf(double pressure);
};

#endif
