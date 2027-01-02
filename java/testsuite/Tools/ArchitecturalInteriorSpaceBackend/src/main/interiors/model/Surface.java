package interiors.model;

/**
A surface that the user can name, as the wall that begins in the corner 2 of a room.

@param name it is made of ids, so it is the same after any edit
@param group the surfaces of the element that take a material together, or null
@param kind null for a part of a piece of furniture, whose usual material is in the catalog
@param length of a wall, where it can be painted; null for the others
*/
public record Surface(String name, String group, SurfaceKind kind, Double length, Double height)
{
    public static Surface of(String name, String group, SurfaceKind kind)
    {
        return new Surface(name, group, kind, null, null);
    }

    public boolean isWall()
    {
        return length != null;
    }
}
