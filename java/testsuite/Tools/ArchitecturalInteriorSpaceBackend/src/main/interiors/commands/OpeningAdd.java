package interiors.commands;

import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.model.Partition;
import interiors.model.SurfacedElement;
import interiors.planar.Grid;
import java.util.Locale;

/**
A door, a window or a passage. What is not given is the usual one of its kind.

@param surface name of the wall; it is not needed for a partition
@param distance from the start of the wall
@param open of a door; true by default
*/
public record OpeningAdd(
    OpeningKind kind,
    String host,
    String surface,
    double distance,
    Double width,
    Double height,
    Double sill,
    Boolean open,
    String name,
    Boolean snap) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Values.needed(kind, "kind");
        SurfacedElement wallOwner = editor.get(host, SurfacedElement.class, "something with walls");
        String wall = surface == null && wallOwner instanceof Partition partition ?
            partition.leftSide().surface() : surface;
        Values.needed(wall, "surface");
        Boolean isOpen = kind == OpeningKind.DOOR ? Values.or(open, true) : open;
        String label = kind.name().charAt(0) + kind.name().substring(1).toLowerCase(Locale.ROOT);
        editor.put(new Opening(editor.newId("opening"), editor.nameOr(name, label), kind, host, wall,
            Values.or(snap, true) ? Grid.snapped(distance) : Grid.cleaned(distance),
            Values.or(width, kind.getDefaultWidth()),
            Values.or(height, kind.getDefaultHeight()),
            Values.or(sill, kind.getDefaultSill()), isOpen, null));
    }
}
