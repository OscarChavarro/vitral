package interiors.model;

/** Two spaces that are one: nothing is between them, and they may overlap */
public record Join(String first, String second)
{
    public boolean has(String space)
    {
        return first.equals(space) || second.equals(space);
    }

    public boolean has(String space, String other)
    {
        return has(space) && has(other);
    }
}
