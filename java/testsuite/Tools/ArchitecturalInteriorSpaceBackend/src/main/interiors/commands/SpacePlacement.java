package interiors.commands;

import interiors.model.Corner;
import interiors.model.Space;
import interiors.planar.Point;
import interiors.planar.Polygons;

/** Where a new space, or one that moves, ends */
final class SpacePlacement
{
    private SpacePlacement()
    {
    }

    static Space placed(EnvironmentEditor editor, Space space, boolean snap, boolean join)
    {
        // A wrong shape has no walls to measure, and the rules say what is wrong with it
        if ( !Polygons.isSimple(space.corners().stream().map(Corner::point).toList()) ) {
            return space;
        }
        if ( join ) {
            editor.joinWithNeighbors(space);
            return space;
        }
        if ( !snap ) {
            return space;
        }
        Point offset = NeighborSnap.offsetFor(editor.current(), space);
        return space.movedBy(offset.x(), offset.y());
    }
}
