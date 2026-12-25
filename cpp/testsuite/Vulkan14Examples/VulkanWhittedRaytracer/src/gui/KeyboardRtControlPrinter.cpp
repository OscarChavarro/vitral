#include "gui/KeyboardRtControlPrinter.h"

#include <cstdio>

const char *
KeyboardRtControlPrinter::beerPresetName(int preset)
{
    switch (preset) {
    case 1:
        return "green";
    case 2:
        return "amber";
    case 3:
        return "blue";
    case 0:
    default:
        return "clear";
    }
}

void
KeyboardRtControlPrinter::printRtControlsState(int refractionBounces,
    int refractionBouncesLimit, bool beerLambertEnabled, float beerLambertDensity,
    int beerLambertPreset, bool parametricGeometry)
{
    printf("[RT Controls] bounces=%d/%d, beer=%s, density=%.3f, preset=%s, "
           "geometry=%s\n",
        refractionBounces, refractionBouncesLimit,
        beerLambertEnabled ? "on" : "off", beerLambertDensity,
        beerPresetName(beerLambertPreset),
        parametricGeometry ? "parametric" : "mesh");
    fflush(stdout);
}
