package interiors.commands;

import java.util.List;
import java.util.Optional;

import interiors.catalog.FurnitureKind;
import interiors.catalog.FurniturePlace;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Partition;
import interiors.model.Position;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.WallSegment;
import interiors.rules.FurnitureBody;
import interiors.rules.WallMount;

/** Where a new piece of furniture, or one that changes, ends */
final class FurniturePlacement
{
    private FurniturePlacement()
    {
    }

    /**
    @param isSnapped whether the sides of the piece go to the grid; an oblique one only has its center there
    @return the piece over the floor, or with its back in the nearest wall
    */
    static Furniture placed(Environment environment, Furniture piece, boolean isSnapped)
    {
        Optional<FurnitureKind> kind = piece.findKind();
        // The rules say what is wrong with it
        if ( kind.isEmpty() || piece.position() == null ) {
            return piece;
        }
        if ( kind.get().place() == FurniturePlace.WALL ) {
            return WallMount.onNearestWall(environment, piece, isSnapped);
        }
        Position asked = piece.position();
        Furniture onFloor = piece.withPosition(new Position(asked.x(), asked.y(), 0.0));
        if ( !isSnapped ) {
            return onFloor;
        }
        boolean isStraight = Math.abs(Math.IEEEremainder(piece.yaw(), 90.0)) < Grid.TOLERANCE;
        Point place = asked.overFloor();
        Point corner = isStraight ? lowCornerOf(onFloor) : place;
        return onFloor.withPosition(onFloor.position().plus(
            Grid.snapped(corner.x()) - corner.x(), Grid.snapped(corner.y()) - corner.y(), 0.0));
    }

    /** @return the piece with its new sizes, and its back where it was */
    static Furniture resized(Environment environment, Furniture before, Furniture after)
    {
        Optional<FurnitureKind> kind = after.findKind();
        if ( kind.isEmpty() || kind.get().place() == FurniturePlace.WALL ) {
            return placed(environment, after, false);
        }
        double growth = kind.get().depthOf(after.parameters()) - kind.get().depthOf(before.parameters());
        Point center = after.placed(new Point(0.0, -growth / 2.0));
        return after.withPosition(new Position(center.x(), center.y(), after.position().z()));
    }

    /**
    A wall that moved takes its pieces with it.

    @param original the environment before the command
    */
    static void followWalls(EnvironmentEditor editor, Environment original)
    {
        Environment now = editor.current();
        for ( Furniture piece : now.list(Furniture.class) ) {
            boolean isLeft = piece.findKind().filter(kind -> kind.place() == FurniturePlace.WALL).isPresent() &&
                original.find(piece.id()).filter(piece::equals).isPresent() &&
                WallMount.findWall(now, piece).isEmpty();
            if ( isLeft ) {
                WallMount.findWall(original, piece).flatMap(wall -> sameWall(now, wall)).ifPresent(wall ->
                    editor.put(WallMount.onWall(piece, wall, wall.positionOf(piece.position().overFloor()))));
            }
        }
    }

    private static Optional<WallSegment> sameWall(Environment environment, WallSegment wall)
    {
        return environment.find(wall.element(), Space.class).flatMap(space -> space.findWall(wall.surface()))
            .or(() -> environment.find(wall.element(), Partition.class).map(WallMount::sidesOf)
                .flatMap(sides -> sides.stream()
                    .filter(side -> side.surface().equals(wall.surface())).findFirst()));
    }

    private static Point lowCornerOf(Furniture piece)
    {
        List<Point> outline = FurnitureBody.of(piece).outline();
        return new Point(outline.stream().mapToDouble(Point::x).min().orElseThrow(),
            outline.stream().mapToDouble(Point::y).min().orElseThrow());
    }
}
