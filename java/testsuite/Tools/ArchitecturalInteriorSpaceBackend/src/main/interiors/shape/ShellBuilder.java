package interiors.shape;

import interiors.model.Environment;
import interiors.model.Opening;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.rules.OpeningSide;
import java.util.ArrayList;
import java.util.List;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

/**
Makes the solid of the building: its walls, floors and ceilings in one piece, with the partitions, and with
the air of the rooms and of the openings taken out.

It remembers the pieces of its last building, so the next one only makes what changed. It is for one
environment, and for one thread at a time.
*/
public final class ShellBuilder
{
    /** What is cut goes out of the solid this much, where it has to go through it */
    private static final double MARGIN = 0.05;

    private final ShellPieces pieces;

    /** @param isStrict whether each step checks the whole solid, which takes longer than making it */
    public ShellBuilder(boolean isStrict)
    {
        pieces = new ShellPieces(isStrict);
    }

    /**
    @return the solid of an environment that keeps the rules; without faces when there are no spaces. It must
    not be changed
    @throws ShellException when the solids of Vitral cannot be like this building
    */
    public PolyhedralBoundedSolid build(Environment environment)
    {
        List<SpaceShape> spaces = environment.list(Space.class).stream()
            .map(space -> shapeOf(environment, space)).toList();
        List<OpeningCut> cuts = new ArrayList<>();
        environment.list(Opening.class).forEach(opening -> addCuts(environment, opening, cuts));
        return pieces.build(spaces, cuts);
    }

    static SpaceShape shapeOf(Environment environment, Space space)
    {
        Footprint footprint = Footprint.around(space.outline(), environment.wallThickness());
        double bottom = -environment.floorThickness();
        double top = space.height() + environment.ceilingThickness();
        List<Prism> courtyards = footprint.courtyards().stream()
            .map(courtyard -> new Prism(Outlines.reversed(courtyard), bottom - MARGIN, top + MARGIN)).toList();
        List<String> joined = environment.joins().stream().filter(join -> join.has(space.id()))
            .map(join -> join.first().equals(space.id()) ? join.second() : join.first()).sorted().toList();
        return new SpaceShape(space.id(), new Prism(footprint.outline(), bottom, top), courtyards,
            new Prism(space.outline(), 0.0, space.height()), listPartitions(environment, space), joined);
    }

    /** @return its partitions, and the ones of the spaces joined with it */
    private static List<Prism> listPartitions(Environment environment, Space space)
    {
        List<Prism> partitions = new ArrayList<>();
        for ( Partition partition : environment.list(Partition.class) ) {
            boolean isOwn = partition.space().equals(space.id());
            if ( !isOwn && !environment.areJoined(partition.space(), space.id()) ) {
                continue;
            }
            PartitionShape shape = PartitionShape.of(
                partition, environment.find(partition.space(), Space.class).orElseThrow());
            if ( isOwn || shape.touches(space.outline()) ) {
                double top = shape.reaches(space.height()) ? space.height() + MARGIN : partition.height();
                partitions.add(new Prism(shape.footprint(), -MARGIN, top));
            }
        }
        return partitions;
    }

    static void addCuts(Environment environment, Opening opening, List<OpeningCut> cuts)
    {
        OpeningShape shape = OpeningShape.of(environment, opening);
        String host = environment.find(opening.host(), Partition.class).map(Partition::space).orElse(opening.host());
        String other = OpeningSide.of(environment, opening).space();
        for ( OpeningShape.Cut cut : shape.listCuts() ) {
            boolean touchesHost = cut.from() < Grid.TOLERANCE;
            boolean touchesOther = other != null && cut.to() > shape.depth() - Grid.TOLERANCE;
            List<String> spaces = new ArrayList<>();
            if ( touchesHost || !touchesOther ) {
                spaces.add(host);
            }
            if ( touchesOther && !spaces.contains(other) ) {
                spaces.add(other);
            }
            cuts.add(new OpeningCut(opening.id(), List.copyOf(spaces),
                new Prism(shape.footprintOf(cut), opening.sill(), opening.top())));
        }
    }
}
