package interiors.shape;

import interiors.planar.Point;
import interiors.planar.Polygons;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.function.Supplier;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidOperationException;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidStructuralCopy;

/**
The booleans of the building. The plan is divided by halves, always at the same places, until each part has
one space. The solids of each part are made from the ones of its halves and are remembered, so a change
repeats only the parts that have it.

There are two solids: the walls as if they had no air, and all the air, where the openings join the spaces.
The last boolean takes one out of the other.
*/
final class ShellPieces
{
    /** Side of the square that is divided, larger than any plan */
    private static final double WHOLE_SIZE = 8192.0;
    /** Spaces that begin at less than this are not separated: they are joined ones */
    private static final double SMALLEST_SIZE = 0.01;
    private static final double TOUCH = 1.0e-3;

    private final boolean isStrict;
    private Map<Object, PolyhedralBoundedSolid> before = new HashMap<>();
    private Map<Object, PolyhedralBoundedSolid> now = new HashMap<>();

    /**
    @param kind what the solid is
    @param spaces all that it depends on, with `cuts`
    */
    private record Key(Kind kind, List<SpaceShape> spaces, List<OpeningCut> cuts)
    {
    }

    private enum Kind
    {
        WALLS, AIR, SHELL
    }

    /** A rectangle of the plan */
    private record Zone(double x, double y, double sizeX, double sizeY)
    {
        boolean isWide()
        {
            return sizeX >= sizeY;
        }

        Zone half(boolean isSecond)
        {
            return isWide() ? new Zone(isSecond ? x + sizeX / 2.0 : x, y, sizeX / 2.0, sizeY) :
                new Zone(x, isSecond ? y + sizeY / 2.0 : y, sizeX, sizeY / 2.0);
        }

        boolean isInSecondHalf(Point point)
        {
            return isWide() ? point.x() >= x + sizeX / 2.0 : point.y() >= y + sizeY / 2.0;
        }
    }

    ShellPieces(boolean isStrict)
    {
        this.isStrict = isStrict;
    }

    PolyhedralBoundedSolid build(List<SpaceShape> spaces, List<OpeningCut> cuts)
    {
        if ( spaces.isEmpty() ) {
            return new PolyhedralBoundedSolid();
        }
        now = new HashMap<>();
        PolyhedralBoundedSolid shell = remember(new Key(Kind.SHELL, spaces, cuts), () -> {
            Zone whole = new Zone(-WHOLE_SIZE / 2.0, -WHOLE_SIZE / 2.0, WHOLE_SIZE, WHOLE_SIZE);
            PolyhedralBoundedSolid walls = wallsOf(spaces, whole);
            PolyhedralBoundedSolid air = airOf(spaces, cuts, whole);
            return operate(walls, air, PolyhedralBoundedSolidModeler.SUBTRACT, () -> idsOf(spaces));
        });
        before = now;
        return shell;
    }

    /** A solid that is remembered must not be changed */
    private PolyhedralBoundedSolid remember(Key key, Supplier<PolyhedralBoundedSolid> maker)
    {
        PolyhedralBoundedSolid solid = now.get(key);
        if ( solid == null ) {
            solid = before.get(key);
        }
        if ( solid == null ) {
            solid = maker.get();
        }
        now.put(key, solid);
        return solid;
    }

    private PolyhedralBoundedSolid wallsOf(List<SpaceShape> spaces, Zone zone)
    {
        return remember(new Key(Kind.WALLS, spaces, List.of()), () -> {
            if ( spaces.size() == 1 ) {
                SpaceShape space = spaces.get(0);
                return subtractAll(space.outer(), space.courtyards(), space.id());
            }
            Halves halves = divide(spaces, zone);
            PolyhedralBoundedSolid first = wallsOf(halves.first(), halves.firstZone());
            PolyhedralBoundedSolid second = wallsOf(halves.second(), halves.secondZone());
            return touch(halves) ? operate(first, second, PolyhedralBoundedSolidModeler.UNION,
                () -> findCulprits(halves)) : together(first, second);
        });
    }

    private PolyhedralBoundedSolid airOf(List<SpaceShape> spaces, List<OpeningCut> cuts, Zone zone)
    {
        return remember(new Key(Kind.AIR, spaces, cuts), () -> {
            PolyhedralBoundedSolid air;
            List<OpeningCut> pending = cuts;
            if ( spaces.size() == 1 ) {
                SpaceShape space = spaces.get(0);
                air = subtractAll(space.inner(), space.partitions(), space.id());
            }
            else {
                Halves halves = divide(spaces, zone);
                List<OpeningCut> firstCuts = cutsInside(cuts, halves.first());
                List<OpeningCut> secondCuts = cutsInside(cuts, halves.second());
                PolyhedralBoundedSolid first = airOf(halves.first(), firstCuts, halves.firstZone());
                PolyhedralBoundedSolid second = airOf(halves.second(), secondCuts, halves.secondZone());
                air = areJoined(halves) ? operate(first, second, PolyhedralBoundedSolidModeler.UNION,
                    () -> idsOf(spaces)) : together(first, second);
                Set<OpeningCut> done = new HashSet<>(firstCuts);
                done.addAll(secondCuts);
                pending = cuts.stream().filter(cut -> !done.contains(cut)).toList();
            }
            return pending.isEmpty() ? air : addCuts(air, pending);
        });
    }

    private PolyhedralBoundedSolid addCuts(PolyhedralBoundedSolid air, List<OpeningCut> cuts)
    {
        PolyhedralBoundedSolid all = new PolyhedralBoundedSolid();
        cuts.forEach(cut -> all.merge(cut.prism().toSolid()));
        return operate(air, all, PolyhedralBoundedSolidModeler.UNION,
            () -> cuts.stream().map(OpeningCut::opening).distinct().toList());
    }

    private PolyhedralBoundedSolid subtractAll(Prism prism, List<Prism> others, String id)
    {
        PolyhedralBoundedSolid solid = prism.toSolid();
        for ( Prism other : others ) {
            solid = operate(solid, other.toSolid(), PolyhedralBoundedSolidModeler.SUBTRACT, () -> List.of(id));
        }
        return solid;
    }

    /** @return the two solids as one, when they do not touch */
    private static PolyhedralBoundedSolid together(PolyhedralBoundedSolid first, PolyhedralBoundedSolid second)
    {
        PolyhedralBoundedSolid both = PolyhedralBoundedSolidStructuralCopy.copy(first);
        both.merge(PolyhedralBoundedSolidStructuralCopy.copy(second));
        return both;
    }

    /** @param culprits who is told when it cannot be done */
    private PolyhedralBoundedSolid operate(PolyhedralBoundedSolid first, PolyhedralBoundedSolid second,
        int operation, Supplier<List<String>> culprits)
    {
        try {
            return PolyhedralBoundedSolidModeler.setOp(first, second, operation, false, true, isStrict);
        }
        catch ( PolyhedralBoundedSolidOperationException e ) {
            List<String> elements = culprits.get();
            throw new ShellException("The solid of " + String.join(", ", elements) +
                " cannot be made: " + e.getMessage(), elements, e);
        }
    }

    /** @return the spaces of each half whose walls cannot be joined, or all when it is not because of two of them */
    private List<String> findCulprits(Halves halves)
    {
        Set<String> culprits = new LinkedHashSet<>();
        for ( SpaceShape first : halves.first() ) {
            for ( SpaceShape second : halves.second() ) {
                if ( !Polygons.areFarther(first.outer().outline(), second.outer().outline(), TOUCH) ) {
                    try {
                        PolyhedralBoundedSolidModeler.setOp(first.outer().toSolid(), second.outer().toSolid(),
                            PolyhedralBoundedSolidModeler.UNION, false, true, isStrict);
                    }
                    catch ( PolyhedralBoundedSolidOperationException e ) {
                        culprits.add(first.id());
                        culprits.add(second.id());
                    }
                }
            }
        }
        if ( culprits.isEmpty() ) {
            culprits.addAll(idsOf(halves.first()));
            culprits.addAll(idsOf(halves.second()));
        }
        return new ArrayList<>(culprits);
    }

    /** The spaces of a zone in two parts that are not empty */
    private record Halves(List<SpaceShape> first, Zone firstZone, List<SpaceShape> second, Zone secondZone)
    {
    }

    private static Halves divide(List<SpaceShape> spaces, Zone zone)
    {
        Zone part = zone;
        while ( Math.max(part.sizeX(), part.sizeY()) > SMALLEST_SIZE ) {
            Zone current = part;
            List<SpaceShape> first = spaces.stream()
                .filter(space -> !current.isInSecondHalf(space.place())).toList();
            List<SpaceShape> second = spaces.stream()
                .filter(space -> current.isInSecondHalf(space.place())).toList();
            if ( !first.isEmpty() && !second.isEmpty() ) {
                return new Halves(first, part.half(false), second, part.half(true));
            }
            part = part.half(first.isEmpty());
        }
        return new Halves(spaces.subList(0, 1), part, spaces.subList(1, spaces.size()), part);
    }

    private static boolean touch(Halves halves)
    {
        return halves.first().stream().anyMatch(first -> halves.second().stream().anyMatch(second ->
            !Polygons.areFarther(first.outer().outline(), second.outer().outline(), TOUCH)));
    }

    private static boolean areJoined(Halves halves)
    {
        List<String> second = idsOf(halves.second());
        return halves.first().stream().anyMatch(space -> space.joined().stream().anyMatch(second::contains));
    }

    private static List<OpeningCut> cutsInside(List<OpeningCut> cuts, List<SpaceShape> spaces)
    {
        List<String> ids = idsOf(spaces);
        return cuts.stream().filter(cut -> ids.containsAll(cut.spaces())).toList();
    }

    private static List<String> idsOf(List<SpaceShape> spaces)
    {
        return spaces.stream().map(SpaceShape::id).toList();
    }
}
