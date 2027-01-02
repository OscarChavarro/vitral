package interiors.commands;

import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;

/** A wall inside a room, or a counter when it is low */
public record PartitionAdd(
    Point start,
    Point end,
    Double thickness,
    Double height,
    String name,
    Boolean snap) implements Command
{
    private static final double DEFAULT_THICKNESS = 0.1;

    @Override
    public void apply(EnvironmentEditor editor)
    {
        Values.needed(start, "start");
        Values.needed(end, "end");
        boolean isSnapped = Values.or(snap, true);
        Point first = isSnapped ? start.snapped() : start.cleaned();
        Point second = isSnapped ? end.snapped() : end.cleaned();
        Space space = editor.current().list(Space.class).stream()
            .filter(each -> Polygons.containsSegment(each.outline(), first, second)).findFirst()
            .orElseThrow(() -> new InvalidCommandException(Rule.PARTITION_OUTSIDE_SPACE,
                "No room nor corridor has the whole partition"));
        editor.put(new Partition(editor.newId("partition"), editor.nameOr(name, "Partition"), space.id(),
            first, second, Values.or(thickness, DEFAULT_THICKNESS), Values.or(height, space.height()), null));
    }
}
