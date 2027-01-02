package interiors.shape;

import java.util.ArrayList;
import java.util.List;
import java.util.stream.Stream;

import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import interiors.rules.FurnitureBody;
import interiors.rules.PlanOutline;
import interiors.rules.WallMount;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSurfaceClaim;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Gives to the outside of the building what the large parts of the furniture hide of the floor and of the walls. So that
part has no light to compute, and the rest is divided by its outline: a patch that is half under a cabinet would take
some light to under it.
*/
final class CoverBuilder
{
    /** What is narrower than this, in meters, hides nothing: a narrow patch beside it would have a wrong light */
    private static final double SMALLEST_SIDE = 0.1;
    /** When the parts hide this much of the rectangle around them, they hide all of it */
    private static final double WHOLE_PART = 0.8;

    private final SlotTable slots;
    private final List<Furniture> pieces;
    private final List<WallSegment> walls;

    CoverBuilder(Environment environment, SlotTable slots)
    {
        this.slots = slots;
        pieces = environment.list(Furniture.class);
        walls = Stream.concat(
            environment.list(Space.class).stream().flatMap(space -> space.listWalls().stream()),
            environment.list(Partition.class).stream().flatMap(partition -> WallMount.sidesOf(partition).stream()))
            .toList();
    }

    /** What a part hides of a wall */
    private record Cover(double from, double to, double bottom, double top)
    {
        double area()
        {
            return (to - from) * (top - bottom);
        }

        boolean isWide()
        {
            return Math.min(to - from, top - bottom) > SMALLEST_SIDE;
        }
    }

    List<SolidSurfaceClaim> build()
    {
        List<SolidSurfaceClaim> claims = new ArrayList<>();
        for ( Furniture piece : pieces ) {
            FurnitureBody body = FurnitureBody.of(piece);
            coverFloor(body, claims);
            walls.stream().filter(wall -> isNear(wall, body)).forEach(wall -> coverWall(wall, body, claims));
        }
        return claims;
    }

    private void coverFloor(FurnitureBody body, List<SolidSurfaceClaim> claims)
    {
        List<List<Point>> outlines = body.parts().stream().filter(part -> part.bottom() < Grid.TOLERANCE)
            .map(PlanOutline::outline).toList();
        double area = outlines.stream().mapToDouble(Polygons::signedArea).sum();
        if ( area > WHOLE_PART * Polygons.signedArea(body.outline()) ) {
            outlines = List.of(body.outline());
        }
        outlines.stream().filter(CoverBuilder::isWide)
            .forEach(outline -> claims.add(claim(Outlines.flat(outline, 0.0))));
    }

    /** @return whether a convex outline has no side shorter than the smallest one */
    private static boolean isWide(List<Point> outline)
    {
        for ( int i = 0; i < outline.size(); i++ ) {
            if ( outline.get(i).distanceTo(outline.get((i + 1) % outline.size())) < SMALLEST_SIDE ) {
                return false;
            }
        }
        return true;
    }

    private void coverWall(WallSegment wall, FurnitureBody body, List<SolidSurfaceClaim> claims)
    {
        List<Cover> covers = new ArrayList<>();
        for ( PlanOutline part : body.parts() ) {
            List<Point> outline = part.outline();
            for ( int i = 0; i < outline.size(); i++ ) {
                Point start = outline.get(i);
                Point end = outline.get((i + 1) % outline.size());
                if ( isAgainst(wall, start, end) ) {
                    covers.add(new Cover(
                        wall.positionOf(start), wall.positionOf(end), part.bottom(), part.top()));
                }
            }
        }
        if ( covers.isEmpty() ) {
            return;
        }
        Cover whole = new Cover(
            covers.stream().mapToDouble(Cover::from).min().orElseThrow(),
            covers.stream().mapToDouble(Cover::to).max().orElseThrow(),
            covers.stream().mapToDouble(Cover::bottom).min().orElseThrow(),
            covers.stream().mapToDouble(Cover::top).max().orElseThrow());
        boolean isWhole = covers.stream().mapToDouble(Cover::area).sum() > WHOLE_PART * whole.area();
        // As the wall looks, which is to the piece
        (isWhole ? List.of(whole) : covers).stream().filter(Cover::isWide)
            .forEach(cover -> claims.add(claim(Outlines.upright(
                wall.pointAt(cover.to()), wall.pointAt(cover.from()), cover.bottom(), cover.top()))));
    }

    private static boolean isNear(WallSegment wall, FurnitureBody body)
    {
        return !Polygons.areFarther(List.of(wall.start(), wall.end()), body.outline(), Grid.TOLERANCE);
    }

    private static boolean isAgainst(WallSegment wall, Point start, Point end)
    {
        double tolerance = 2.0 * Grid.TOLERANCE;
        return Math.abs(wall.depthOf(start)) < tolerance && Math.abs(wall.depthOf(end)) < tolerance &&
            wall.positionOf(end) > tolerance && wall.positionOf(start) < wall.length() - tolerance &&
            end.minus(start).dot(wall.direction()) > 0.0;
    }

    private SolidSurfaceClaim claim(ArrayList<Vector3Dd> polygon)
    {
        return new SolidSurfaceClaim(polygon, slots.numberOf(Slot.OUTSIDE), ClaimBuilder.COVER_ORDER);
    }
}
