package interiors.acoustics;

import interiors.io.JsonFormat;
import interiors.model.Environment;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.rules.FurnitureBody;
import interiors.shape.BuildingVolume;
import interiors.shape.ShellException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.EnumMap;
import java.util.List;
import java.util.Map;
import java.util.stream.IntStream;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionCell;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionElement;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionPolygonBuilder;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionSubdivision;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionTree;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Divides the space of an environment in convex cells that no surface crosses, and writes them as JSON */
public final class BspExporter
{
    /** It changes when the same environment would have another file */
    public static final String VERSION = "1";

    /** Ten times the precision of the corners of the skin */
    private static final double TOLERANCE = 1.0e-4;
    /** From the building to the sides of the domain, in meters */
    private static final double MARGIN = 1.0;

    /**
    @param file the content of `bsp.json`
    @param milliseconds that it took to divide the space, without its polygons
    */
    public record Result(BspExport content, byte[] file, long milliseconds)
    {
    }

    private BspExporter()
    {
    }

    /** @throws ShellException when there is no building, or its solid cannot be made */
    public static Result make(Environment environment, AcousticSettings settings)
    {
        List<AcousticPolygon> polygons = AcousticModel.listPolygons(environment, settings);
        if ( polygons.isEmpty() ) {
            throw new ShellException("There are no rooms to divide", List.of(), null);
        }
        long start = System.nanoTime();
        BinarySpacePartitionSubdivision subdivision = divide(polygons);
        long end = System.nanoTime();
        BinarySpacePartitionTree tree = subdivision.getTree();
        List<CellKind> kinds = listKinds(environment, settings, subdivision);
        Map<CellKind, Integer> cells = new EnumMap<>(CellKind.class);
        kinds.forEach(kind -> cells.merge(kind, 1, Integer::sum));
        BspExport content = new BspExport(polygons.size(), tree.getPlaneCount(), tree.getNodeCount(),
            tree.getLeafCount(), cells, subdivision.getDepth());
        String json = JsonFormat.writeLine(fileOf(polygons, settings, content, subdivision, kinds));
        return new Result(content, json.getBytes(StandardCharsets.UTF_8), (end - start) / 1_000_000);
    }

    static BinarySpacePartitionSubdivision divide(List<AcousticPolygon> polygons)
    {
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox.empty();
        for ( AcousticPolygon polygon : polygons ) {
            for ( Vector3Dd corner : polygon.corners() ) {
                bounds = bounds.expandedBy(corner);
            }
        }
        Vector3Dd margin = new Vector3Dd(MARGIN, MARGIN, MARGIN);
        return BinarySpacePartitionPolygonBuilder.build(cornersOf(polygons),
            new AxisAlignedBoundingBox(bounds.getMin().subtract(margin), bounds.getMax().add(margin)),
            TOLERANCE, BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT);
    }

    static ArrayList<ArrayList<Vector3Dd>> cornersOf(List<AcousticPolygon> polygons)
    {
        ArrayList<ArrayList<Vector3Dd>> corners = new ArrayList<>();
        polygons.forEach(polygon -> corners.add(new ArrayList<>(polygon.corners())));
        return corners;
    }

    static List<CellKind> listKinds(
        Environment environment, AcousticSettings settings, BinarySpacePartitionSubdivision subdivision)
    {
        BuildingVolume building = new BuildingVolume(environment);
        List<FurnitureBody> pieces = !settings.furniture() ? List.of() :
            AcousticModel.listPieces(environment).stream().map(FurnitureBody::of).toList();
        return IntStream.range(0, subdivision.getTree().getLeafCount()).mapToObj(leaf -> {
            Vector3Dd middle = middleOf(subdivision.makeCell(leaf));
            if ( building.isSolid(middle) ) {
                return CellKind.WALL;
            }
            if ( !building.isAir(middle) ) {
                return CellKind.OUTSIDE;
            }
            return pieces.stream().anyMatch(piece -> contains(piece, middle)) ? CellKind.FURNITURE : CellKind.AIR;
        }).toList();
    }

    private static boolean contains(FurnitureBody piece, Vector3Dd point)
    {
        return point.z() > piece.bottom() && point.z() < piece.top() &&
            Polygons.contains(piece.outline(), new Point(point.x(), point.y()));
    }

    /** @return a point inside of a cell, as it is convex */
    private static Vector3Dd middleOf(BinarySpacePartitionCell cell)
    {
        Vector3Dd sum = new Vector3Dd();
        int count = 0;
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            for ( Vector3Dd corner : cell.getWallPolygon(i) ) {
                sum = sum.add(corner);
                count++;
            }
        }
        return sum.multiply(1.0 / count);
    }

    private static BspFile fileOf(List<AcousticPolygon> polygons, AcousticSettings settings,
        BspExport counts, BinarySpacePartitionSubdivision subdivision, List<CellKind> kinds)
    {
        BinarySpacePartitionTree tree = subdivision.getTree();
        List<double[]> planes = IntStream.range(0, tree.getPlaneCount()).mapToObj(i -> {
            InfinitePlane plane = tree.getPlane(i);
            Vector3Dd normal = plane.getCoefficients();
            return new double[] {normal.x(), normal.y(), normal.z(), plane.getConstantCoefficient()};
        }).toList();
        List<int[]> nodes = IntStream.range(0, tree.getNodeCount()).mapToObj(i -> {
            BinarySpacePartitionElement node = BinarySpacePartitionElement.ofNode(i);
            return new int[] {
                tree.getPlaneIndexOf(node), codeOf(tree.getChild(node, 0)), codeOf(tree.getChild(node, 1))};
        }).toList();
        List<BspFile.Leaf> leaves = IntStream.range(0, tree.getLeafCount()).mapToObj(i -> new BspFile.Leaf(
            kinds.get(i), numbersOf(tree.getBounds(BinarySpacePartitionElement.ofLeaf(i))),
            subdivision.getPolygonsOf(i))).toList();
        List<BspFile.Polygon> faces = IntStream.range(0, polygons.size()).mapToObj(i -> new BspFile.Polygon(
            subdivision.getPlaneIndexOf(i), polygons.get(i).acoustic(), polygons.get(i).surfaces(),
            polygons.get(i).corners().stream().map(corner ->
                new double[] {corner.x(), corner.y(), corner.z()}).toList())).toList();
        return new BspFile(VERSION, subdivision.getTolerance(),
            BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT, settings, counts,
            numbersOf(tree.getBounds(tree.getRoot())), planes, nodes, leaves, faces);
    }

    private static int codeOf(BinarySpacePartitionElement element)
    {
        return element.isLeaf() ? -1 - element.getIndex() : element.getIndex();
    }

    private static double[] numbersOf(AxisAlignedBoundingBox box)
    {
        return new double[] {box.getMin().x(), box.getMin().y(), box.getMin().z(),
            box.getMax().x(), box.getMax().y(), box.getMax().z()};
    }
}
