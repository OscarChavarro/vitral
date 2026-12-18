package vsdk.toolkit.common.color;

/**
Pastel colors that tell apart the elements of a list: the hue of each one is
the one of the element before turned by the golden angle, so that near
elements never look alike, however many there are.
*/
public final class PastelColors
{
    private static final double GOLDEN_ANGLE = 137.508;
    private static final double SATURATION = 0.65;
    private static final double LIGHTNESS = 0.75;

    private PastelColors()
    {
    }

    /**
    The color of the element in a place of a list, from 0
    @param firstHue the hue of the first one, in degrees: 0 is red
    */
    public static ColorRgb colorOf(double firstHue, int order)
    {
        final double hue = (firstHue + order * GOLDEN_ANGLE) % 360.0 / 360.0;
        final double q = LIGHTNESS + SATURATION - LIGHTNESS * SATURATION;
        final double p = 2.0 * LIGHTNESS - q;
        return new ColorRgb(channel(p, q, hue + 1.0 / 3.0), channel(p, q, hue), channel(p, q, hue - 1.0 / 3.0));
    }

    private static double channel(double p, double q, double hue)
    {
        double t = hue;
        if ( t < 0.0 ) {
            t += 1.0;
        }
        if ( t > 1.0 ) {
            t -= 1.0;
        }
        if ( t < 1.0 / 6.0 ) {
            return p + (q - p) * 6.0 * t;
        }
        if ( t < 1.0 / 2.0 ) {
            return q;
        }
        if ( t < 2.0 / 3.0 ) {
            return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
        }
        return p;
    }
}
