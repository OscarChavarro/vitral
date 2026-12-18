#include "vsdk/toolkit/common/VSDK.h"
#include <math.h>

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/PastelColors.h"

static const double GOLDEN_ANGLE = 137.508;
static const double SATURATION = 0.65;
static const double LIGHTNESS = 0.75;

ColorRgb PastelColors::colorOf(double firstHue, long order)
{
    const double hue = fmod(firstHue + order * GOLDEN_ANGLE, 360.0) / 360.0;
    const double q = LIGHTNESS + SATURATION - LIGHTNESS * SATURATION;
    const double p = 2.0 * LIGHTNESS - q;
    return ColorRgb(channel(p, q, hue + 1.0 / 3.0), channel(p, q, hue), channel(p, q, hue - 1.0 / 3.0));
}

double PastelColors::channel(double p, double q, double hue)
{
    double t = hue;
    if (t < 0.0)
    {
        t += 1.0;
    }
    if (t > 1.0)
    {
        t -= 1.0;
    }
    if (t < 1.0 / 6.0)
    {
        return p + (q - p) * 6.0 * t;
    }
    if (t < 1.0 / 2.0)
    {
        return q;
    }
    if (t < 2.0 / 3.0)
    {
        return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
    }
    return p;
}
