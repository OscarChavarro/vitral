package interiors.model;

/**
A material of the library of an environment.

@param reflectance part of the light that it gives back, diffuse
@param acoustic name of its acoustic material: several colors can sound the same
*/
public record Material(String id, String name, Color reflectance, String acoustic)
{
    /** No real surface gives back more light than this */
    public static final double LARGEST_REFLECTANCE = 0.9;
}
