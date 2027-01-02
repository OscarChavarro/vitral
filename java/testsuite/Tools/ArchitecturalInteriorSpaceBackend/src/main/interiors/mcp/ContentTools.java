package interiors.mcp;

import interiors.access.Visitor;
import interiors.catalog.FurnitureCatalog;
import interiors.catalog.FurnitureCategory;
import interiors.catalog.FurnitureKind;
import interiors.catalog.FurnitureParameter;
import interiors.catalog.FurniturePlace;
import interiors.catalog.FurnitureSlot;
import interiors.model.Environment;
import interiors.model.Paint;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.model.Surface;
import interiors.model.SurfacedElement;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.WallSegment;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

/** What can be put in an environment: materials, furniture and sounds */
final class ContentTools
{
    private record Nothing()
    {
    }

    private record Name(String environment)
    {
    }

    private record Owner(String environment, String element)
    {
    }

    private record Search(String folder, String text)
    {
    }

    /** @param sizes the usual value, the smallest one and the largest one of each parameter */
    private record Piece(String kind, String name, FurnitureCategory category, FurniturePlace place,
        Map<String, List<Double>> sizes, Map<String, String> surfaces)
    {
    }

    /** @param start of a wall, from where the distances along it are measured; null for the others, as the next ones */
    private record Part(String surface, String group, String material, Point start, Point end, Double length,
        Double height)
    {
    }

    private ContentTools()
    {
    }

    static List<Tool> listTools()
    {
        return List.of(
            Tool.of("material_list", Name.class, true, (visitor, arguments) -> {
                Environment environment = visitor.workspace().getState(arguments.environment()).environment();
                return ToolAnswer.of(Map.of(
                    "materials", environment.materials(), "defaults", environment.defaultMaterials()));
            }),
            Tool.of("surface_list", Owner.class, true, ContentTools::listSurfaces),
            Tool.of("catalog_list", Nothing.class, true, (visitor, arguments) ->
                ToolAnswer.of(FurnitureCatalog.listKinds().stream().map(ContentTools::pieceOf).toList())),
            Tool.of("sound_list", Search.class, true, (visitor, arguments) ->
                ToolAnswer.of(visitor.sounds().list(arguments.folder(), arguments.text()))));
    }

    private static Piece pieceOf(FurnitureKind kind)
    {
        Map<String, List<Double>> sizes = new TreeMap<>();
        for ( FurnitureParameter size : kind.parameters() ) {
            sizes.put(size.name(), List.of(size.value(), size.minimum(), size.maximum()));
        }
        Map<String, String> surfaces = new TreeMap<>();
        for ( FurnitureSlot slot : kind.slots() ) {
            surfaces.put(slot.name(), slot.material());
        }
        return new Piece(kind.id(), kind.name(), kind.category(), kind.place(), sizes, surfaces);
    }

    private static ToolAnswer listSurfaces(Visitor visitor, Owner arguments)
    {
        Environment environment = visitor.workspace().getState(arguments.environment()).environment();
        SurfacedElement owner = environment.find(arguments.element(), SurfacedElement.class).orElseThrow(
            () -> new InvalidCommandException(Rule.UNKNOWN_ELEMENT,
                "There is no element " + arguments.element() + " with surfaces"));
        List<WallSegment> walls = owner instanceof Space space ? space.listWalls() :
            owner instanceof Partition partition ? List.of(partition.leftSide(), partition.rightSide()) : List.of();
        List<Part> parts = owner.listSurfaces().stream().map(surface ->
            partOf(environment, owner, surface, walls)).toList();
        List<Paint> paints = environment.list(Paint.class).stream()
            .filter(paint -> paint.element().equals(owner.id())).toList();
        return ToolAnswer.of(Map.of("surfaces", parts, "paints", paints));
    }

    private static Part partOf(Environment environment, SurfacedElement owner, Surface surface, List<WallSegment> walls)
    {
        String material = environment.materialOf(owner, surface);
        return walls.stream().filter(wall -> wall.surface().equals(surface.name())).findFirst()
            .map(wall -> new Part(surface.name(), surface.group(), material, wall.start(), wall.end(),
                Grid.cleaned(wall.length()), wall.height()))
            .orElseGet(() -> new Part(surface.name(), surface.group(), material, null, null, null, null));
    }
}
