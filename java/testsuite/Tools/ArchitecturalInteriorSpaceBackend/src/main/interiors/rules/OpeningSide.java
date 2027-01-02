package interiors.rules;

import interiors.model.Environment;
import interiors.model.Opening;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import java.util.List;
import java.util.Optional;

/**
Where an opening leads to, and the piece of wall that it crosses.

@param space the room or corridor at the other side; null outside of the building
@param depth thickness of the wall there
@param footprint what it takes of the floor
*/
public record OpeningSide(String space, double depth, List<Point> footprint)
{
    /** Walls of this many thicknesses, or less, between two spaces are only one wall */
    private static final double COMMON_WALL_THICKNESSES = 2.0;
    private static final double HAIR = 1.0e-3;

    public boolean isOutside()
    {
        return space == null;
    }

    /** @return the other side of a valid opening */
    public static OpeningSide of(Environment environment, Opening opening)
    {
        WallSegment wall = wallOf(environment, opening);
        Optional<Partition> partition = environment.find(opening.host(), Partition.class);
        if ( partition.isPresent() ) {
            return sideOf(partition.get().space(), partition.get().thickness(), wall, opening);
        }

        double thickness = environment.wallThickness();
        double reach = COMMON_WALL_THICKNESSES * thickness;
        List<Point> zone = footprintOf(wall, opening, 0.0, reach);
        OpeningSide side = null;
        for ( Space space : environment.list(Space.class) ) {
            if ( space.id().equals(opening.host()) ) {
                continue;
            }
            List<Point> outline = space.outline();
            if ( Polygons.areFarther(zone, outline, HAIR) ) {
                continue;
            }
            // A hair apart from both sides of the wall, where another space can touch it
            if ( Polygons.distance(footprintOf(wall, opening, HAIR, thickness - HAIR), outline) == 0.0 ) {
                throw new InvalidCommandException(Rule.OPENING_WITHOUT_WALL,
                    opening.id() + " is where " + space.id() + " leaves no wall",
                    opening.id(), space.id());
            }
            Optional<WallSegment> opposite = space.listWalls().stream()
                .filter(each -> isInFront(wall, opening, each, reach)).findFirst();
            if ( opposite.isPresent() ) {
                checkOpposite(wall, opening, opposite.get());
                side = sideOf(space.id(), wall.depthOf(opposite.get().start()), wall, opening);
            }
            else if ( Polygons.distance(footprintOf(wall, opening, HAIR, reach - HAIR), outline) == 0.0 ) {
                throw new InvalidCommandException(Rule.OPENING_HALF_BLOCKED,
                    opening.id() + " does not go straight into " + space.id(), opening.id(), space.id());
            }
        }
        return side != null ? side : sideOf(null, thickness, wall, opening);
    }

    /** @return what a valid opening takes of the floor, and `reach` meters more at each side of its wall */
    public static List<Point> zoneOf(Environment environment, Opening opening, double reach)
    {
        return footprintOf(
            wallOf(environment, opening), opening, -reach, of(environment, opening).depth() + reach);
    }

    /** @return the wall of an opening, which must exist */
    public static WallSegment wallOf(Environment environment, Opening opening)
    {
        Optional<WallSegment> wall = environment.find(opening.host(), Space.class)
            .flatMap(space -> space.findWall(opening.surface()));
        if ( wall.isEmpty() ) {
            wall = environment.find(opening.host(), Partition.class).map(Partition::leftSide)
                .filter(side -> side.surface().equals(opening.surface()));
        }
        return wall.orElseThrow(() -> new InvalidCommandException(Rule.UNKNOWN_SURFACE,
            opening.host() + " has no wall " + opening.surface() + " for an opening",
            opening.id(), opening.host()));
    }

    private static boolean isInFront(WallSegment wall, Opening opening, WallSegment other, double reach)
    {
        double depth = wall.depthOf(other.start());
        return wall.isOpposite(other) && depth > Grid.TOLERANCE && depth < reach + Grid.TOLERANCE &&
            wall.positionOf(other.end()) < opening.distance() + opening.width() - Grid.TOLERANCE &&
            wall.positionOf(other.start()) > opening.distance() + Grid.TOLERANCE;
    }

    private static void checkOpposite(WallSegment wall, Opening opening, WallSegment other)
    {
        // The other wall goes in the contrary sense
        double margin = OpeningRules.MARGIN - Grid.TOLERANCE;
        boolean isInside = wall.positionOf(other.end()) + margin <= opening.distance() &&
            wall.positionOf(other.start()) - margin >= opening.distance() + opening.width() &&
            opening.top() <= other.height() + Grid.TOLERANCE;
        if ( !isInside ) {
            throw new InvalidCommandException(Rule.OPENING_HALF_BLOCKED,
                opening.id() + " does not fit in the wall " + other.surface() + " of " + other.element(),
                opening.id(), other.element());
        }
    }

    private static OpeningSide sideOf(String space, double depth, WallSegment wall, Opening opening)
    {
        return new OpeningSide(space, Grid.cleaned(depth),
            wall.footprint(opening.distance(), opening.distance() + opening.width(), depth));
    }

    private static List<Point> footprintOf(WallSegment wall, Opening opening, double from, double to)
    {
        Point offset = wall.outward();
        return wall.footprint(opening.distance(), opening.distance() + opening.width(), to - from).stream()
            .map(point -> point.plus(offset, from)).toList();
    }
}
