package interiors.acoustics;

import interiors.io.JsonFormat;
import interiors.model.Position;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.nio.charset.StandardCharsets;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionCell;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionElement;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionTree;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** A `bsp.json` that was read, to ask for its cells */
public final class DividedSpace
{
    private final BspFile file;
    private final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();

    private DividedSpace(BspFile file)
    {
        this.file = file;
        file.planes().forEach(plane -> tree.addPlane(new InfinitePlane(plane[0], plane[1], plane[2], plane[3])));
        AxisAlignedBoundingBox[] bounds = new AxisAlignedBoundingBox[file.nodes().size()];
        // The children of a node are after it
        for ( int i = bounds.length - 1; i >= 0; i-- ) {
            bounds[i] = boundsOf(file.nodes().get(i)[1], bounds).enclosing(boundsOf(file.nodes().get(i)[2], bounds));
        }
        for ( int i = 0; i < bounds.length; i++ ) {
            int[] node = file.nodes().get(i);
            tree.addNode(node[0], elementOf(node[1]), elementOf(node[2]), bounds[i]);
        }
        file.leaves().forEach(leaf -> tree.addLeaf(boxOf(leaf.bounds())));
        tree.finish();
    }

    /** @throws InvalidCommandException when it is not such a file, or is of another version */
    public static DividedSpace read(byte[] content)
    {
        BspFile file = JsonFormat.read(new String(content, StandardCharsets.UTF_8), BspFile.class);
        if ( !BspExporter.VERSION.equals(file.version()) ) {
            throw new InvalidCommandException(
                Rule.MALFORMED, "The space was divided by other version: divide it again");
        }
        return new DividedSpace(file);
    }

    public BspExport getCounts()
    {
        return file.counts();
    }

    public AcousticSettings getSettings()
    {
        return file.settings();
    }

    public int getLeafCount()
    {
        return tree.getLeafCount();
    }

    /** @return the leaf that has a point; out of the domain, the nearest one in the order of the tree */
    public int findLeaf(Position point)
    {
        return tree.findLeaf(new Vector3Dd(point.x(), point.y(), point.z()));
    }

    public CellKind getKind(int leaf)
    {
        return file.leaves().get(leaf).kind();
    }

    public SpaceCell describe(int leaf)
    {
        BspFile.Leaf found = file.leaves().get(leaf);
        double volume = BinarySpacePartitionCell.ofElement(
            tree, BinarySpacePartitionElement.ofLeaf(leaf), file.tolerance()).getVolume();
        return new SpaceCell(leaf, found.kind(), found.bounds(), volume, found.polygons().stream().map(polygon ->
            new SpaceCell.Wall(polygon, file.polygons().get(polygon).acoustic(),
                file.polygons().get(polygon).surfaces())).toList());
    }

    private AxisAlignedBoundingBox boundsOf(int code, AxisAlignedBoundingBox[] nodes)
    {
        return code >= 0 ? nodes[code] : boxOf(file.leaves().get(-1 - code).bounds());
    }

    private static BinarySpacePartitionElement elementOf(int code)
    {
        return code >= 0 ? BinarySpacePartitionElement.ofNode(code) : BinarySpacePartitionElement.ofLeaf(-1 - code);
    }

    private static AxisAlignedBoundingBox boxOf(double[] numbers)
    {
        return new AxisAlignedBoundingBox(new Vector3Dd(numbers[0], numbers[1], numbers[2]),
            new Vector3Dd(numbers[3], numbers[4], numbers[5]));
    }
}
