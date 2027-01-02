package interiors.rules;

import java.util.Comparator;
import java.util.List;
import java.util.Optional;
import java.util.stream.Stream;

import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Partition;
import interiors.model.Position;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.WallSegment;

/** The pieces of furniture whose back is in a wall */
public final class WallMount
{
    private static final double QUARTER_TURN = 90.0;
    /** A wall farther than this from the asked place is not taken */
    private static final double REACH = 1.0;
    private static final double ANGLE_TOLERANCE = 1.0e-3;

    private WallMount()
    {
    }

    /** @return the wall that has the whole width of the back of a piece; none when there is none */
    public static Optional<WallSegment> findWall(Environment environment, Furniture piece)
    {
        return listWalls(environment).filter(wall -> isOn(wall, piece)).findFirst();
    }

    public static boolean isOn(WallSegment wall, Furniture piece)
    {
        double half = widthOf(piece) / 2.0;
        double place = wall.positionOf(piece.position().overFloor());
        return Math.abs(wall.depthOf(piece.position().overFloor())) < 2.0 * Grid.TOLERANCE &&
            place - half > -2.0 * Grid.TOLERANCE && place + half < wall.length() + 2.0 * Grid.TOLERANCE &&
            Math.abs(Math.IEEEremainder(piece.yaw() - yawFor(wall), 360.0)) < ANGLE_TOLERANCE;
    }

    /**
    @param isSnapped whether its left side goes to the grid, measured along the wall
    @return the piece with its back in the nearest wall where it fits
    @throws InvalidCommandException when there is none near
    */
    public static Furniture onNearestWall(Environment environment, Furniture piece, boolean isSnapped)
    {
        Point place = piece.position().overFloor();
        double width = widthOf(piece);
        WallSegment wall = listWalls(environment)
            .filter(each -> width < each.length() + Grid.TOLERANCE && distanceTo(each, place, width) < REACH)
            .min(Comparator.comparingDouble(each -> distanceTo(each, place, width)))
            .orElseThrow(() -> new InvalidCommandException(Rule.FURNITURE_NEEDS_WALL,
                piece.id() + " needs a wall, and none near has " + Grid.cleaned(width) + " m for it", piece.id()));
        double start = wall.positionOf(place) - width / 2.0;
        return onWall(piece, wall, (isSnapped ? Grid.snapped(start) : start) + width / 2.0);
    }

    /** @param distance from the start of the wall to the middle of the piece, which stays inside the wall */
    public static Furniture onWall(Furniture piece, WallSegment wall, double distance)
    {
        double half = widthOf(piece) / 2.0;
        Point place = wall.pointAt(Math.max(half, Math.min(wall.length() - half, distance)));
        return piece.withPlace(new Position(
            Grid.cleaned(place.x()), Grid.cleaned(place.y()), piece.position().z()), yawFor(wall));
    }

    public static List<WallSegment> sidesOf(Partition partition)
    {
        return List.of(partition.leftSide(), partition.rightSide());
    }

    private static Stream<WallSegment> listWalls(Environment environment)
    {
        return Stream.concat(
            environment.list(Space.class).stream().flatMap(space -> space.listWalls().stream()),
            environment.list(Partition.class).stream().flatMap(partition -> sidesOf(partition).stream()));
    }

    /** @return from a point to the nearest place of the middle of the piece */
    private static double distanceTo(WallSegment wall, Point place, double width)
    {
        double position = Math.max(width / 2.0, Math.min(wall.length() - width / 2.0, wall.positionOf(place)));
        return wall.pointAt(position).distanceTo(place);
    }

    /** @return the turn that puts the back of a piece, its +Y, into the wall */
    private static double yawFor(WallSegment wall)
    {
        Point outward = wall.outward();
        return Grid.cleaned(Math.toDegrees(Math.atan2(outward.y(), outward.x())) - QUARTER_TURN);
    }

    private static double widthOf(Furniture piece)
    {
        return piece.findKind().orElseThrow().widthOf(piece.parameters());
    }
}
