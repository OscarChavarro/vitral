package interiors.acoustics;

import interiors.catalog.FurniturePlace;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.rules.FurnitureBody;
import interiors.shape.BuildingSkin;
import interiors.shape.FurnitureShape;
import interiors.shape.PatchSizes;
import interiors.shape.ShellBuilder;
import interiors.shape.Slot;
import interiors.shape.SlotTable;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.stream.IntStream;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ReentrantPolygonClipper;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinPatch;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** The polygons of an environment for the sound: few and large ones */
final class AcousticModel
{
    /** Name of the surface of a piece of furniture that is only its box */
    static final String BOX = "box";
    /** Two polygons that share less than this, in meters, do not share anything */
    private static final double TOLERANCE = 1.0e-4;

    private AcousticModel()
    {
    }

    /** @throws interiors.shape.ShellException when the solid of the building cannot be made */
    static List<AcousticPolygon> listPolygons(Environment environment, AcousticSettings settings)
    {
        List<AcousticPolygon> polygons = new ArrayList<>();
        BuildingSkin skin = new BuildingSkin(environment, new ShellBuilder(false).build(environment));
        SlotTable slots = skin.getSlots();
        List<SolidSkinPatch> parts = skin.listVisualPatches(PatchSizes.ANY);
        for ( SolidSkinPatch patch : settings.walls() ? skin.listAllAcousticPolygons() : skin.listAcousticPolygons() ) {
            List<Integer> found = parts.stream()
                .filter(part -> part.getFace() == patch.getFace() && overlap(part, patch))
                .map(SolidSkinPatch::getSlot).distinct().sorted().toList();
            polygons.add(new AcousticPolygon(
                found.stream().map(slots::slotOf).filter(slot -> !slot.isOutside()).toList(),
                slots.materialOf(found.get(0)).acoustic(),
                patch.getCorners().stream().map(BuildingSkin::rounded).toList()));
        }
        if ( settings.furniture() ) {
            listPieces(environment).forEach(piece -> addBox(environment, piece, polygons));
        }
        return polygons;
    }

    static List<Furniture> listPieces(Environment environment)
    {
        return environment.list(Furniture.class).stream().filter(Furniture::acoustic).toList();
    }

    private static boolean overlap(SolidSkinPatch part, SolidSkinPatch window)
    {
        ArrayList<Vector3Dd> rest = part.getCorners();
        List<Vector3Dd> corners = window.getCorners();
        for ( int i = 0; i < corners.size() && !rest.isEmpty(); i++ ) {
            Vector3Dd edge = corners.get((i + 1) % corners.size()).subtract(corners.get(i));
            Vector3Dd outward = edge.crossProduct(window.getNormal()).normalized();
            rest = ReentrantPolygonClipper.clipToHalfSpace(
                rest, outward, corners.get(i).dotProduct(outward), TOLERANCE);
        }
        return !rest.isEmpty();
    }

    /** What is against the floor or the wall of the piece is left out: no sound arrives there */
    private static void addBox(Environment environment, Furniture piece, List<AcousticPolygon> polygons)
    {
        FurnitureBody body = FurnitureBody.of(piece);
        List<Point> outline = body.outline();
        List<List<Vector3Dd>> faces = new ArrayList<>();
        faces.add(outline.stream().map(point -> new Vector3Dd(point.x(), point.y(), body.top())).toList());
        if ( body.bottom() > Grid.TOLERANCE ) {
            faces.add(IntStream.range(0, outline.size()).mapToObj(i -> outline.get(outline.size() - 1 - i))
                .map(point -> new Vector3Dd(point.x(), point.y(), body.bottom())).toList());
        }
        // The third side is the back
        int back = body.kind().place() == FurniturePlace.WALL ? 2 : -1;
        IntStream.range(0, outline.size()).filter(i -> i != back).forEach(i -> {
            Point start = outline.get(i);
            Point end = outline.get((i + 1) % outline.size());
            faces.add(List.of(new Vector3Dd(start.x(), start.y(), body.bottom()),
                new Vector3Dd(end.x(), end.y(), body.bottom()), new Vector3Dd(end.x(), end.y(), body.top()),
                new Vector3Dd(start.x(), start.y(), body.top())));
        });
        List<Slot> surfaces = List.of(new Slot(piece.id(), BOX));
        String acoustic = acousticOf(environment, piece);
        faces.forEach(face -> polygons.add(new AcousticPolygon(
            surfaces, acoustic, face.stream().map(BuildingSkin::rounded).toList())));
    }

    /** @return the acoustic material with the largest part of the surface of a piece */
    private static String acousticOf(Environment environment, Furniture piece)
    {
        SlotTable slots = new SlotTable(environment);
        Map<String, Double> areas = new TreeMap<>();
        for ( FurnitureShape.Face face : FurnitureShape.listFaces(piece, PatchSizes.ANY) ) {
            areas.merge(slots.materialOf(slots.numberOf(new Slot(piece.id(), face.slot()))).acoustic(),
                areaOf(face.corners()), Double::sum);
        }
        return areas.entrySet().stream().max(Map.Entry.comparingByValue()).orElseThrow().getKey();
    }

    private static double areaOf(List<Vector3Dd> corners)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 2; i < corners.size(); i++ ) {
            sum = sum.add(corners.get(i - 1).subtract(corners.get(0))
                .crossProduct(corners.get(i).subtract(corners.get(0))));
        }
        return sum.length() / 2.0;
    }
}
