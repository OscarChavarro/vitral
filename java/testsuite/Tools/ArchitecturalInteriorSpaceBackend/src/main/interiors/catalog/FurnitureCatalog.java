package interiors.catalog;

import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.function.Function;
import java.util.stream.Collectors;

/** The kinds of furniture that there are */
public final class FurnitureCatalog
{
    private static final String DARK_METAL = "dark-metal";
    private static final String BROWN_EDGE = "brown-edge";
    private static final String CREAM = "cream-laminate";
    private static final String GRAY = "gray-plastic";
    private static final String PINE = "pine";
    private static final String WOOD = "light-wood";

    private static final List<FurnitureKind> KINDS = List.of(
        floor("classroom-chair", "Classroom chair", FurnitureCategory.SEATS, false,
            sizes(0.45, 0.35, 0.6, 0.5, 0.4, 0.7, 0.8, 0.6, 1.1),
            List.of(slot("seat", "green-plastic"), slot("legs", DARK_METAL)), SeatShapes::classroomChair),
        floor("office-chair", "Office chair", FurnitureCategory.SEATS, false,
            sizes(0.6, 0.5, 0.8, 0.6, 0.5, 0.8, 0.95, 0.8, 1.3),
            List.of(slot("seat", "orange-fabric"), slot("frame", DARK_METAL)), SeatShapes::officeChair),
        floor("armchair", "Armchair", FurnitureCategory.SEATS, false,
            sizes(0.6, 0.5, 1.0, 0.6, 0.5, 1.0, 0.8, 0.7, 1.2),
            List.of(slot("seat", "blue-fabric"), slot("frame", WOOD)), SeatShapes::armchair),
        floor("bench", "Bench", FurnitureCategory.SEATS, false,
            sizes(1.5, 0.6, 4.0, 0.4, 0.25, 0.8, 0.45, 0.3, 0.6),
            List.of(slot("seat", WOOD), slot("legs", DARK_METAL)), SeatShapes::bench),

        floor("classroom-table", "Classroom table", FurnitureCategory.SURFACES, true,
            sizes(1.2, 0.5, 2.5, 0.6, 0.4, 1.2, 0.75, 0.5, 1.1),
            List.of(slot("top", CREAM), slot("edge", BROWN_EDGE), slot("legs", DARK_METAL)),
            TableShapes::classroomTable),
        floor("desk", "Desk", FurnitureCategory.SURFACES, true,
            sizes(1.4, 1.0, 2.5, 0.7, 0.5, 1.2, 0.75, 0.6, 1.1),
            List.of(slot("top", PINE), slot("edge", PINE), slot("body", PINE), slot("drawers", GRAY)),
            TableShapes::desk),
        floor("corner-desk", "Corner desk", FurnitureCategory.SURFACES, true,
            sizes(1.8, 1.4, 3.0, 1.8, 1.4, 3.0, 0.75, 0.6, 1.1),
            List.of(slot("top", PINE), slot("edge", PINE), slot("body", PINE), slot("drawers", GRAY)),
            TableShapes::cornerDesk),
        floor("round-table", "Round table", FurnitureCategory.SURFACES, true,
            List.of(new FurnitureParameter(FurnitureKind.DIAMETER, 1.1, 0.5, 2.5), height(0.75, 0.4, 1.2)),
            List.of(slot("top", PINE), slot("edge", PINE), slot("legs", DARK_METAL)), TableShapes::roundTable),
        floor("counter", "Counter", FurnitureCategory.SURFACES, true,
            sizes(2.0, 0.6, 6.0, 0.6, 0.4, 1.2, 1.1, 0.7, 1.4),
            List.of(slot("top", CREAM), slot("edge", BROWN_EDGE), slot("body", WOOD)), TableShapes::counter),

        floor("bookcase", "Bookcase", FurnitureCategory.STORAGE, true,
            sizes(0.9, 0.4, 2.5, 0.3, 0.2, 0.6, 1.8, 0.4, 3.0),
            List.of(slot("body", PINE), slot("shelves", PINE)), StorageShapes::bookcase),
        floor("drawers", "Drawers", FurnitureCategory.STORAGE, true,
            sizes(0.45, 0.3, 1.5, 0.55, 0.35, 0.8, 0.65, 0.4, 1.5),
            List.of(slot("body", PINE), slot("drawers", GRAY)), StorageShapes::drawers),
        floor("cabinet", "Cabinet", FurnitureCategory.STORAGE, true,
            sizes(0.9, 0.5, 2.0, 0.45, 0.3, 0.8, 1.8, 0.6, 3.0),
            List.of(slot("body", GRAY), slot("doors", GRAY)), StorageShapes::cabinet),
        wall("wall-shelf", "Wall shelf", FurnitureCategory.STORAGE, 1.4, true,
            sizes(0.9, 0.4, 2.5, 0.25, 0.15, 0.5, 0.35, 0.2, 1.5),
            List.of(slot("body", PINE), slot("shelves", PINE)), StorageShapes::wallShelf),

        wall("blackboard", "Blackboard", FurnitureCategory.WALLS, 0.8, false,
            List.of(width(3.0, 0.6, 8.0), height(1.3, 0.5, 2.5)),
            List.of(slot("board", "green-board"), slot("frame", GRAY)), WallShapes::blackboard),
        wall("screen", "Screen", FurnitureCategory.WALLS, 0.9, false,
            List.of(width(2.0, 0.8, 6.0), height(1.6, 0.6, 4.0)),
            List.of(slot("screen", "white-screen"), slot("frame", GRAY)), WallShapes::screen),
        wall("panel", "Acoustic panel", FurnitureCategory.WALLS, 1.0, false,
            List.of(width(1.2, 0.3, 4.0), new FurnitureParameter(FurnitureKind.DEPTH, 0.05, 0.02, 0.3),
                height(1.2, 0.3, 4.0)),
            List.of(slot("panel", "gray-felt")), WallShapes::panel),
        wall("coat-rack", "Coat rack", FurnitureCategory.WALLS, 1.6, false,
            List.of(width(1.2, 0.3, 5.0)),
            List.of(slot("board", WOOD), slot("hooks", DARK_METAL)), WallShapes::coatRack));

    private static final Map<String, FurnitureKind> BY_ID =
        KINDS.stream().collect(Collectors.toMap(FurnitureKind::id, Function.identity()));

    private FurnitureCatalog()
    {
    }

    public static List<FurnitureKind> listKinds()
    {
        return KINDS;
    }

    public static Optional<FurnitureKind> find(String id)
    {
        return id == null ? Optional.empty() : Optional.ofNullable(BY_ID.get(id));
    }

    private static FurnitureKind floor(String id, String name, FurnitureCategory category, boolean support,
        List<FurnitureParameter> parameters, List<FurnitureSlot> slots, Function<Sizes, BlockList> shape)
    {
        return new FurnitureKind(
            id, name, category, FurniturePlace.FLOOR, 0.0, support, parameters, slots, shape);
    }

    private static FurnitureKind wall(String id, String name, FurnitureCategory category, double elevation,
        boolean support, List<FurnitureParameter> parameters, List<FurnitureSlot> slots,
        Function<Sizes, BlockList> shape)
    {
        return new FurnitureKind(
            id, name, category, FurniturePlace.WALL, elevation, support, parameters, slots, shape);
    }

    private static FurnitureSlot slot(String name, String material)
    {
        return new FurnitureSlot(name, material);
    }

    private static FurnitureParameter width(double value, double minimum, double maximum)
    {
        return new FurnitureParameter(FurnitureKind.WIDTH, value, minimum, maximum);
    }

    private static FurnitureParameter height(double value, double minimum, double maximum)
    {
        return new FurnitureParameter(FurnitureKind.HEIGHT, value, minimum, maximum);
    }

    /** Each size with its limits */
    private static List<FurnitureParameter> sizes(
        double width, double lowestWidth, double highestWidth,
        double depth, double lowestDepth, double highestDepth,
        double height, double lowestHeight, double highestHeight)
    {
        return List.of(width(width, lowestWidth, highestWidth),
            new FurnitureParameter(FurnitureKind.DEPTH, depth, lowestDepth, highestDepth),
            height(height, lowestHeight, highestHeight));
    }
}
