package interiors.rules;

import interiors.model.Environment;
import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.model.Partition;
import interiors.planar.Grid;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import java.util.ArrayList;
import java.util.List;

/** An opening is inside its wall, goes through it, and nothing is in its way */
public final class OpeningRules
{
    /** What is left of the wall at each side of an opening */
    public static final double MARGIN = 0.05;

    private OpeningRules()
    {
    }

    static void check(Environment environment)
    {
        List<Opening> openings = environment.list(Opening.class);
        List<OpeningSide> sides = new ArrayList<>();
        for ( Opening opening : openings ) {
            checkPlace(environment, opening);
            sides.add(OpeningSide.of(environment, opening));
        }
        for ( int i = 0; i < openings.size(); i++ ) {
            for ( int j = i + 1; j < openings.size(); j++ ) {
                checkApart(openings.get(i), sides.get(i), openings.get(j), sides.get(j));
            }
            checkPartitions(environment, openings.get(i), sides.get(i));
        }
    }

    private static void checkPlace(Environment environment, Opening opening)
    {
        String id = opening.id();
        EnvironmentRules.checkPresent(opening.kind(), "kind", id);
        if ( (opening.kind() == OpeningKind.DOOR) != (opening.open() != null) ) {
            throw new InvalidCommandException(Rule.MALFORMED,
                id + ": a door is open or closed, and nothing else is", id);
        }
        WallSegment wall = OpeningSide.wallOf(environment, opening);
        Range.SIZE.check(opening.width(), "The width of " + id, id);
        Range.SIZE.check(opening.height(), "The height of " + id, id);
        Range.NOT_NEGATIVE.check(opening.sill(), "The sill of " + id, id);
        if ( opening.kind() != OpeningKind.WINDOW && opening.sill() != 0.0 ) {
            throw new InvalidCommandException(Rule.OPENING_NEEDS_FLOOR, id + " must begin at the floor", id);
        }
        double margin = MARGIN - Grid.TOLERANCE;
        // Written so that what is not a number is refused
        boolean isInside = opening.distance() >= margin &&
            opening.distance() + opening.width() <= wall.length() - margin &&
            opening.top() <= wall.height() + Grid.TOLERANCE;
        if ( !isInside ) {
            throw new InvalidCommandException(Rule.OPENING_OUTSIDE_WALL,
                id + " does not fit in " + wall.surface() + " of " + wall.element() + ", which has " +
                Grid.cleaned(wall.length()) + " x " + wall.height() + " m", id, wall.element());
        }
    }

    private static void checkApart(Opening first, OpeningSide firstSide, Opening second, OpeningSide secondSide)
    {
        boolean sharesHeight = first.sill() < second.top() + MARGIN - Grid.TOLERANCE &&
            second.sill() < first.top() + MARGIN - Grid.TOLERANCE;
        if ( sharesHeight && !Polygons.areFarther(firstSide.footprint(), secondSide.footprint(), MARGIN) &&
             Polygons.distance(firstSide.footprint(), secondSide.footprint()) <
                 MARGIN - Grid.TOLERANCE ) {
            throw new InvalidCommandException(Rule.OPENINGS_MEET,
                first.id() + " and " + second.id() + " meet", first.id(), second.id());
        }
    }

    private static void checkPartitions(Environment environment, Opening opening, OpeningSide side)
    {
        for ( Partition partition : environment.list(Partition.class) ) {
            if ( !partition.id().equals(opening.host()) &&
                 partition.height() > opening.sill() + Grid.TOLERANCE &&
                 Polygons.distance(side.footprint(), partition.footprint()) < Grid.TOLERANCE ) {
                throw new InvalidCommandException(Rule.PARTITION_BLOCKS_OPENING,
                    partition.id() + " is in the way of " + opening.id(), partition.id(), opening.id());
            }
        }
    }
}
