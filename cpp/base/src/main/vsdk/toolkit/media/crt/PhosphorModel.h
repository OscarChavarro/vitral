#ifndef __PHOSPHOR_MODEL__
#define __PHOSPHOR_MODEL__

#include "java/lang/String.h"

/**
Two component phosphor: the energy the beam leaves splits into a fast
component (the bright flash while the beam writes, decay `tauFast`) and a
slow one (the afterglow, decay `tauSlow`), each with its own color, as in
the classic two exponentials fits of P-type phosphors. Values are
perceptual approximations chosen for the simulator, not calibrated data
(see the README: fidelity is visual).

Colors are linear RGB.
*/
class PhosphorModel {
  private:
    java::String name;
    java::String description;
    float fastColor[3];
    float slowColor[3];
    /** Simulated seconds */
    double tauFast;
    double tauSlow;
    /** Share of the energy that goes to the fast component */
    double fastFraction;

    /// BORROW: `nameRef`, `descriptionRef`: valid during the call; never deleted here.
    static PhosphorModel make(const char *nameRef, const char *descriptionRef,
        float fr, float fg, float fb, float sr, float sg, float sb,
        double tauFast, double tauSlow, double fastFraction);

  public:
    static const int STORAGE_TUBE_PRESET = 3;

    PhosphorModel();

    const java::String &getName() const { return name; }
    const java::String &getDescription() const { return description; }
    /** Linear color, channel 0 to 2 */
    float getFastColor(int channel) const { return fastColor[channel]; }
    float getSlowColor(int channel) const { return slowColor[channel]; }
    double getTauFast() const { return tauFast; }
    double getTauSlow() const { return tauSlow; }
    double getFastFraction() const { return fastFraction; }

    static int getPresetCount();
    /** P4 (white), P31 (green), P7 (blue flash, yellow afterglow), P1 (storage tube green),
    P7-GRAY (as P7, with a gray afterglow of a third of the time: not a historical one) */
    static PhosphorModel getPreset(int index);
    /** @param name such as "P7", in any case
    @return the preset index, or -1 */
    static int findPreset(const java::String &name);
};

#endif
