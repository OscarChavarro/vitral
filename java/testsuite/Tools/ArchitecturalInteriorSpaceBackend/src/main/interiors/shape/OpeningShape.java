package interiors.shape;

import interiors.model.Environment;
import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.planar.Point;
import interiors.planar.WallSegment;
import interiors.rules.OpeningSide;
import java.util.ArrayList;
import java.util.List;

/**
What an opening takes out of its wall. A window or a closed door leaves its leaf in the middle of the wall.

@param depth of the wall there
*/
record OpeningShape(Opening opening, WallSegment wall, double depth)
{
    private static final double LEAF_THICKNESS = 0.04;
    /** The cut goes into the air, so that it does not end in a face of the wall */
    private static final double REACH = 0.01;

    /**
    A part of the depth of the wall that is taken out.

    @param from distance from the inner side of the wall
    */
    record Cut(double from, double to)
    {
    }

    static OpeningShape of(Environment environment, Opening opening)
    {
        return new OpeningShape(opening, OpeningSide.wallOf(environment, opening),
            OpeningSide.of(environment, opening).depth());
    }

    boolean hasLeaf()
    {
        return opening.kind() == OpeningKind.WINDOW ||
            opening.kind() == OpeningKind.DOOR && !opening.open();
    }

    /** @return distance from the inner side of the wall to the leaf */
    double leafStart()
    {
        return (depth - LEAF_THICKNESS) / 2.0;
    }

    double leafEnd()
    {
        return (depth + LEAF_THICKNESS) / 2.0;
    }

    List<Cut> listCuts()
    {
        List<Cut> cuts = new ArrayList<>();
        if ( hasLeaf() ) {
            cuts.add(new Cut(-REACH, leafStart()));
            cuts.add(new Cut(leafEnd(), depth + REACH));
        }
        else {
            cuts.add(new Cut(-REACH, depth + REACH));
        }
        return cuts;
    }

    List<Point> footprintOf(Cut cut)
    {
        return List.of(startAt(cut.from()), startAt(cut.to()), endAt(cut.to()), endAt(cut.from()));
    }

    /** @return the point of its start at some distance into the wall */
    Point startAt(double distance)
    {
        return wall.pointAt(opening.distance()).plus(wall.outward(), distance);
    }

    Point endAt(double distance)
    {
        return wall.pointAt(opening.distance() + opening.width()).plus(wall.outward(), distance);
    }
}
