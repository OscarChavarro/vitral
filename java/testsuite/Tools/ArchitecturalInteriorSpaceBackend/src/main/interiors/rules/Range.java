package interiors.rules;

import interiors.model.Material;
import interiors.planar.Grid;

/** The values that a number can have, both ends included */
public record Range(double minimum, double maximum)
{
    /** Farther than this from the origin there is no building */
    public static final Range COORDINATE = new Range(-1000.0, 1000.0);
    public static final Range THICKNESS = new Range(0.05, 1.0);
    public static final Range HEIGHT = new Range(1.0, 50.0);
    /** Of a piece: an opening, a counter, a light */
    public static final Range SIZE = new Range(0.05, 50.0);
    public static final Range CORRIDOR_WIDTH = new Range(0.5, 50.0);
    public static final Range ANGLE = new Range(-360.0, 360.0);
    public static final Range FRACTION = new Range(0.0, 1.0);
    public static final Range REFLECTANCE = new Range(0.0, Material.LARGEST_REFLECTANCE);
    public static final Range EMITTANCE = new Range(0.0, 1.0e6);
    public static final Range NOT_NEGATIVE = new Range(0.0, 1000.0);

    public void check(double value, String label, String... elements)
    {
        // Written so that what is not a number is refused
        if ( !(value >= minimum - Grid.TOLERANCE && value <= maximum + Grid.TOLERANCE) ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE,
                label + " is " + value + ", and it must be from " + minimum + " to " + maximum, elements);
        }
    }
}
