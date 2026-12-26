#include "vsdk/toolkit/media/crt/PhosphorModel.h"

PhosphorModel::PhosphorModel()
    : tauFast(5.0e-5), tauSlow(0.025), fastFraction(0.85)
{
    for (int i = 0; i < 3; i++) {
        fastColor[i] = 1.0f;
        slowColor[i] = 1.0f;
    }
}

PhosphorModel
PhosphorModel::make(const char *nameRef, const char *descriptionRef, float fr,
    float fg, float fb, float sr, float sg, float sb, double inTauFast,
    double inTauSlow, double inFastFraction)
{
    PhosphorModel p;
    p.name = nameRef;
    p.description = descriptionRef;
    p.fastColor[0] = fr;
    p.fastColor[1] = fg;
    p.fastColor[2] = fb;
    p.slowColor[0] = sr;
    p.slowColor[1] = sg;
    p.slowColor[2] = sb;
    p.tauFast = inTauFast;
    p.tauSlow = inTauSlow;
    p.fastFraction = inFastFraction;
    return p;
}

int
PhosphorModel::getPresetCount()
{
    return 5;
}

PhosphorModel
PhosphorModel::getPreset(int index)
{
    switch (index) {
    case 1:
        return make("P31", "green, short persistence (oscilloscopes, terminals)",
            0.30f, 1.00f, 0.42f, 0.28f, 0.95f, 0.36f, 4.0e-5, 0.015, 0.80);
    case 2:
        return make("P7", "blue flash, long yellow-green afterglow (radar)",
            0.42f, 0.55f, 1.00f, 0.78f, 0.95f, 0.22f, 5.0e-5, 0.250, 0.55);
    case 3:
        return make("P1", "green (direct view storage tube)",
            0.35f, 1.00f, 0.40f, 0.30f, 0.92f, 0.38f, 5.0e-5, 0.030, 0.70);
    case 4:
        return make("P7-GRAY", "blue flash, gray afterglow three times shorter than that of P7",
            0.42f, 0.55f, 1.00f, 0.84f, 0.86f, 0.88f, 5.0e-5, 0.250 / 3.0, 0.55);
    default:
        return make("P4", "white (Sketchpad era vector displays, television)",
            0.86f, 0.92f, 1.00f, 0.95f, 0.88f, 0.62f, 6.0e-5, 0.012, 0.80);
    }
}

int
PhosphorModel::findPreset(const java::String &presetName)
{
    for (int i = 0; i < getPresetCount(); i++) {
        if (getPreset(i).name.equalsIgnoreCase(presetName)) {
            return i;
        }
    }
    return -1;
}
