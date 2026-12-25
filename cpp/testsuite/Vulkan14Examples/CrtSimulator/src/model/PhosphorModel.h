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
  public:
    PhosphorModel();

    java::String name;
    java::String description;
    float fastColor[3];
    float slowColor[3];
    /** Simulated seconds */
    double tauFast;
    double tauSlow;
    /** Share of the energy that goes to the fast component */
    double fastFraction;

    static int getPresetCount();
    /** P4 (white), P31 (green), P7 (blue flash, yellow afterglow), P1 (storage tube green) */
    static PhosphorModel getPreset(int index);
    /** @return the preset index, or -1 */
    static int findPreset(const java::String &name);
    static const int STORAGE_TUBE_PRESET = 3;

  private:
    static PhosphorModel make(const char *name, const char *description,
        float fr, float fg, float fb, float sr, float sg, float sb,
        double tauFast, double tauSlow, double fastFraction);
};

#endif
