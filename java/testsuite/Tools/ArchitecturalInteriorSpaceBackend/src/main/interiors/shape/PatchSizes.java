package interiors.shape;

/**
How the surfaces are divided for the light.

@param largestSize meters; 0 for any
@param largestProportion times that a patch can be longer than its width; 0 for any
@param smallestSize the proportion does not ask for sides shorter than this
*/
public record PatchSizes(double largestSize, double largestProportion, double smallestSize)
{
    /** Only what the corners need. The solver of `rpk` gives wrong shades in some of its large patches */
    public static final PatchSizes ANY = new PatchSizes(0.0, 0.0, 0.0);
    /** Without proportion: `rpk` divides the long patches better, as it leaves the narrow ones darker */
    public static final PatchSizes DEFAULT = new PatchSizes(1.0, 0.0, 0.0);
}
