package interiors.shape;

import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.Opening;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.WallSegment;
import interiors.rules.PlanOutline;
import java.util.ArrayList;
import java.util.EnumMap;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.TreeMap;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkin;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinPatch;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The surfaces of the building, to be drawn.

@param points x, y and z of each corner, in meters
@param surfaces each one with a name, and the patches that it has
@param walls the sides where an opening can be put, as they are measured
@param openings the holes of the doors, windows and passages
*/
public record BuildingMesh(List<Double> points, List<Surface> surfaces, List<WallSegment> walls,
    List<PlanOutline> openings)
{
    /**
    @param element null for the outside of the building
    @param material id in the library of the environment; null for a light, which has its own color
    @param patches the numbers of the points of each one: three or four, counterclockwise from the air
    */
    public record Surface(String element, String surface, String material, List<List<Integer>> patches)
    {
    }

    /** @throws ShellException when a part of the solid is of nobody, which the rules should not allow */
    public static BuildingMesh of(Environment environment, PolyhedralBoundedSolid shell)
    {
        BuildingSkin skin = new BuildingSkin(environment, shell);
        List<Double> points = new ArrayList<>();
        Map<List<Long>, Integer> numbers = new HashMap<>();
        Map<Integer, Surface> surfaces = new HashMap<>();
        for ( SolidSkinPatch patch : skin.listVisualPatches(PatchSizes.ANY) ) {
            if ( patch.getSlot() == SolidSkin.UNCLAIMED ) {
                Vector3Dd place = patch.getCorners().get(0);
                throw new ShellException("The surface at " + place + " has no owner", List.of(), null);
            }
            List<Integer> corners = new ArrayList<>();
            for ( Vector3Dd corner : patch.getCorners() ) {
                corners.add(numberOf(corner, points, numbers));
            }
            surfaces.computeIfAbsent(patch.getSlot(), slot -> newSurface(skin.getSlots(), slot))
                .patches().add(corners);
        }
        List<Surface> all = new ArrayList<>(surfaces.keySet().stream().sorted().map(surfaces::get).toList());
        environment.list(Light.class).forEach(light -> addLight(environment, light, all, points, numbers));
        SlotTable slots = skin.getSlots();
        environment.list(Furniture.class).forEach(piece -> addFurniture(piece, slots, all, points, numbers));
        return new BuildingMesh(points, all,
            listWalls(environment), environment.list(Opening.class).stream()
                .map(opening -> PlanOutline.of(environment, opening)).flatMap(Optional::stream).toList());
    }

    private static void addFurniture(Furniture piece, SlotTable slots, List<Surface> surfaces,
        List<Double> points, Map<List<Long>, Integer> numbers)
    {
        Map<String, Surface> parts = new TreeMap<>();
        for ( FurnitureShape.Face face : FurnitureShape.listFaces(piece, PatchSizes.ANY) ) {
            parts.computeIfAbsent(face.slot(),
                slot -> newSurface(slots, slots.numberOf(new Slot(piece.id(), slot))))
                .patches().add(face.corners().stream().map(corner -> numberOf(corner, points, numbers)).toList());
        }
        surfaces.addAll(parts.values());
    }

    private static void addLight(Environment environment, Light light, List<Surface> surfaces,
        List<Double> points, Map<List<Long>, Integer> numbers)
    {
        Map<LightFace.Part, Surface> parts = new EnumMap<>(LightFace.Part.class);
        for ( LightFace face : LightFace.listFaces(environment, light, 0.0) ) {
            parts.computeIfAbsent(face.part(),
                part -> new Surface(light.id(), part.getSurface(), null, new ArrayList<>()))
                .patches().add(face.corners().stream().map(corner -> numberOf(corner, points, numbers)).toList());
        }
        surfaces.addAll(parts.values());
    }

    private static List<WallSegment> listWalls(Environment environment)
    {
        List<WallSegment> walls = new ArrayList<>();
        environment.list(Space.class).forEach(space -> walls.addAll(space.listWalls()));
        environment.list(Partition.class).forEach(partition -> walls.add(partition.leftSide()));
        return walls;
    }

    private static Surface newSurface(SlotTable slots, int number)
    {
        Slot slot = slots.slotOf(number);
        return new Surface(slot.element(), slot.surface(), slots.materialOf(number).id(), new ArrayList<>());
    }

    private static int numberOf(Vector3Dd corner, List<Double> points, Map<List<Long>, Integer> numbers)
    {
        List<Long> key = List.of(stepsOf(corner.x()), stepsOf(corner.y()), stepsOf(corner.z()));
        return numbers.computeIfAbsent(key, unused -> {
            key.forEach(steps -> points.add(steps / BuildingSkin.STEPS_PER_METER));
            return points.size() / 3 - 1;
        });
    }

    private static long stepsOf(double value)
    {
        return Math.round(value * BuildingSkin.STEPS_PER_METER);
    }
}
