package interiors.shape;

import com.fasterxml.jackson.annotation.JsonIgnore;

/**
A surface of the building that the user can name.

@param element null for the outside of the building
@param surface name in its element
*/
public record Slot(String element, String surface)
{
    public static final Slot OUTSIDE = new Slot(null, "outside");

    @JsonIgnore
    public boolean isOutside()
    {
        return element == null;
    }
}
