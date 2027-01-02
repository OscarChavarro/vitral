package interiors.shape;

import interiors.model.Environment;
import interiors.model.Opening;
import interiors.model.Paint;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.model.WallPoint;
import interiors.planar.Point;
import interiors.planar.WallSegment;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSurfaceClaim;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Tells where the surface of each slot should be. What is over the same place goes by the order of the
constants below.
*/
public final class ClaimBuilder
{
    /** Of what the furniture hides, which `CoverBuilder` claims */
    static final int COVER_ORDER = 0;
    private static final int PAINT_ORDER = 1;
    private static final int OPENING_ORDER = 2;
    private static final int PARTITION_ORDER = 3;
    private static final int SPACE_ORDER = 4;
    private static final int OUTSIDE_ORDER = 5;

    private final Environment environment;
    private final SlotTable slots;
    private final ArrayList<SolidSurfaceClaim> claims = new ArrayList<>();

    public ClaimBuilder(Environment environment, SlotTable slots)
    {
        this.environment = environment;
        this.slots = slots;
    }

    public ArrayList<SolidSurfaceClaim> build()
    {
        claims.clear();
        environment.list(Paint.class).forEach(this::claimPaint);
        environment.list(Opening.class).forEach(this::claimOpening);
        environment.list(Partition.class).forEach(this::claimPartition);
        environment.list(Space.class).forEach(this::claimSpace);
        environment.list(Space.class).forEach(this::claimOutside);
        return claims;
    }

    private void claim(ArrayList<Vector3Dd> polygon, Slot slot, int order)
    {
        claims.add(new SolidSurfaceClaim(polygon, slots.numberOf(slot), order));
    }

    private void claimSpace(Space space)
    {
        List<Point> outline = space.outline();
        claim(Outlines.flat(outline, 0.0), new Slot(space.id(), "floor"), SPACE_ORDER);
        claim(Outlines.flat(Outlines.reversed(outline), space.height()), new Slot(space.id(), "ceiling"), SPACE_ORDER);
        for ( WallSegment wall : space.listWalls() ) {
            claim(Outlines.upright(wall.end(), wall.start(), 0.0, wall.height()),
                new Slot(space.id(), wall.surface()), SPACE_ORDER);
        }
    }

    private void claimOutside(Space space)
    {
        Footprint footprint = Footprint.around(space.outline(), environment.wallThickness());
        double bottom = -environment.floorThickness();
        double top = space.height() + environment.ceilingThickness();
        claimOutside(footprint, top, false);
        claimOutside(footprint, bottom, true);
        for ( List<Point> contour : footprint.listContours() ) {
            for ( int i = 0; i < contour.size(); i++ ) {
                claim(Outlines.upright(contour.get(i), contour.get((i + 1) % contour.size()), bottom, top),
                    Slot.OUTSIDE, OUTSIDE_ORDER);
            }
        }
    }

    private void claimOutside(Footprint footprint, double height, boolean isBelow)
    {
        List<Point> outline = isBelow ? Outlines.reversed(footprint.outline()) : footprint.outline();
        SolidSurfaceClaim claim = new SolidSurfaceClaim(
            Outlines.flat(outline, height), slots.numberOf(Slot.OUTSIDE), OUTSIDE_ORDER);
        footprint.courtyards().forEach(courtyard -> claim.addHole(Outlines.flat(courtyard, height)));
        claims.add(claim);
    }

    private void claimPartition(Partition partition)
    {
        PartitionShape shape = PartitionShape.of(
            partition, environment.find(partition.space(), Space.class).orElseThrow());
        List<Point> footprint = shape.footprint();
        String id = partition.id();
        double top = partition.height();
        // The footprint goes from the left start to the right one, the right end and the left end
        claim(Outlines.upright(footprint.get(3), footprint.get(0), 0.0, top), new Slot(id, "left"), PARTITION_ORDER);
        claim(Outlines.upright(footprint.get(0), footprint.get(1), 0.0, top), new Slot(id, "start"), PARTITION_ORDER);
        claim(Outlines.upright(footprint.get(1), footprint.get(2), 0.0, top), new Slot(id, "right"), PARTITION_ORDER);
        claim(Outlines.upright(footprint.get(2), footprint.get(3), 0.0, top), new Slot(id, "end"), PARTITION_ORDER);
        claim(Outlines.flat(footprint, top), new Slot(id, "top"), PARTITION_ORDER);
    }

    private void claimOpening(Opening opening)
    {
        OpeningShape shape = OpeningShape.of(environment, opening);
        String id = opening.id();
        double bottom = opening.sill();
        double top = opening.top();
        double depth = shape.depth();
        List<Point> footprint = shape.footprintOf(new OpeningShape.Cut(0.0, depth));
        claim(Outlines.flat(footprint, bottom), new Slot(id, "sill"), OPENING_ORDER);
        claim(Outlines.flat(Outlines.reversed(footprint), top), new Slot(id, "lintel"), OPENING_ORDER);
        claim(Outlines.upright(shape.startAt(depth), shape.startAt(0.0), bottom, top),
            new Slot(id, "jamb-start"), OPENING_ORDER);
        claim(Outlines.upright(shape.endAt(0.0), shape.endAt(depth), bottom, top),
            new Slot(id, "jamb-end"), OPENING_ORDER);
        if ( shape.hasLeaf() ) {
            claim(Outlines.upright(shape.endAt(shape.leafStart()), shape.startAt(shape.leafStart()), bottom, top),
                new Slot(id, Opening.INNER_LEAF), OPENING_ORDER);
            claim(Outlines.upright(shape.startAt(shape.leafEnd()), shape.endAt(shape.leafEnd()), bottom, top),
                new Slot(id, "leaf-outer"), OPENING_ORDER);
        }
    }

    private void claimPaint(Paint paint)
    {
        WallSegment wall = environment.find(paint.element(), Space.class)
            .flatMap(space -> space.findWall(paint.surface()))
            .orElseGet(() -> environment.find(paint.element(), Partition.class).orElseThrow().leftSide());
        // No wall of a room or a corridor is called only "right"
        boolean isRight = paint.surface().equals("right");
        double depth = isRight ? environment.find(paint.element(), Partition.class).orElseThrow().thickness() : 0.0;
        ArrayList<Vector3Dd> polygon = new ArrayList<>();
        double area = 0.0;
        for ( int i = 0; i < paint.polygon().size(); i++ ) {
            WallPoint point = paint.polygon().get(i);
            WallPoint next = paint.polygon().get((i + 1) % paint.polygon().size());
            area += point.distance() * next.height() - next.distance() * point.height();
            Point place = wall.pointAt(point.distance()).plus(wall.outward(), depth);
            polygon.add(new Vector3Dd(place.x(), place.y(), point.height()));
        }
        // Counterclockwise along the wall and up, it looks into the wall
        if ( area > 0.0 != isRight ) {
            Collections.reverse(polygon);
        }
        claim(polygon, new Slot(paint.id(), SlotTable.PAINT), PAINT_ORDER);
    }
}
