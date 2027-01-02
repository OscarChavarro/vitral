package interiors.shape;

import interiors.model.Environment;
import interiors.model.Opening;
import interiors.model.Space;
import interiors.planar.Point;
import interiors.planar.Polygons;
import java.util.ArrayList;
import java.util.List;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Where a building has air and where it has walls, from the same pieces as its solid */
public final class BuildingVolume
{
    private final List<SpaceShape> spaces;
    private final List<OpeningCut> cuts = new ArrayList<>();

    public BuildingVolume(Environment environment)
    {
        spaces = environment.list(Space.class).stream()
            .map(space -> ShellBuilder.shapeOf(environment, space)).toList();
        environment.list(Opening.class).forEach(opening -> ShellBuilder.addCuts(environment, opening, cuts));
    }

    /** @return whether a point that is in no surface has the air of a space or of an opening */
    public boolean isAir(Vector3Dd point)
    {
        // The partitions of a space are also in the spaces that are joined with it
        boolean isInside = spaces.stream().anyMatch(space -> contains(space.inner(), point)) &&
            spaces.stream().filter(space -> contains(space.inner(), point))
                .noneMatch(space -> space.partitions().stream().anyMatch(partition -> contains(partition, point)));
        return isInside || cuts.stream().anyMatch(cut -> contains(cut.prism(), point));
    }

    /** @return whether it is in the walls, the floor, the ceiling or a partition */
    public boolean isSolid(Vector3Dd point)
    {
        return !isAir(point) && spaces.stream().anyMatch(space -> contains(space.outer(), point) &&
            space.courtyards().stream().noneMatch(courtyard -> contains(courtyard, point)));
    }

    private static boolean contains(Prism prism, Vector3Dd point)
    {
        return point.z() > prism.bottom() && point.z() < prism.top() &&
            Polygons.contains(prism.outline(), new Point(point.x(), point.y()));
    }
}
