package interiors.commands;

import interiors.model.Paint;
import interiors.model.SurfacedElement;
import interiors.model.WallPoint;
import java.util.List;

/** Gives a material to a part of a wall */
public record SurfacePaint(
    String element,
    String surface,
    List<WallPoint> polygon,
    String material,
    String name) implements Command
{
    public SurfacePaint
    {
        polygon = List.copyOf(polygon);
    }

    @Override
    public void apply(EnvironmentEditor editor)
    {
        editor.get(element, SurfacedElement.class, "something with surfaces");
        editor.put(new Paint(editor.newId("paint"), editor.nameOr(name, "Paint"), element, surface, polygon, material));
    }
}
