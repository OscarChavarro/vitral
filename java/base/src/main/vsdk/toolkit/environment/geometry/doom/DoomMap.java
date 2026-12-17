package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Bounds2Di;
import vsdk.toolkit.common.linealAlgebra.Vector2Di;

/**
The 3D world of a map of the Doom engine, as its lumps describe it: walls,
floors, ceilings and sky, and the structures over them (sectors, BSP, grid
of blocks of lines, table of sight between sectors). Things are not part of
it.

Elements refer to each other by their index in the lists of the map. Values
are those of the WAD: map units, 16 bit binary angles, names of textures
and flats.
*/
public class DoomMap
{
    // The index of no sector
    public static final int NO_SECTOR = -1;

    private final String name;
    private final DoomSkyBackground skyBackground;
    private final ArrayList<Vector2Di> vertices;
    private final ArrayList<DoomSector> sectors;
    private final ArrayList<DoomLineSide> lineSides;
    private final ArrayList<DoomLine> lines;
    private final ArrayList<DoomBspLineSegment> lineSegments;
    private final ArrayList<DoomBspLeaf> leaves;
    private final ArrayList<DoomBspNode> nodes;
    private final DoomLineBlockGrid lineBlockGrid;
    private final DoomSectorSightTable sectorSightTable;

    public DoomMap(String inName, DoomSkyBackground inSkyBackground, ArrayList<Vector2Di> inVertices,
                   ArrayList<DoomSector> inSectors, ArrayList<DoomLineSide> inLineSides, ArrayList<DoomLine> inLines,
                   ArrayList<DoomBspLineSegment> inLineSegments, ArrayList<DoomBspLeaf> inLeaves,
                   ArrayList<DoomBspNode> inNodes, DoomLineBlockGrid inLineBlockGrid,
                   DoomSectorSightTable inSectorSightTable)
    {
        name = inName;
        skyBackground = inSkyBackground;
        vertices = new ArrayList<Vector2Di>(inVertices);
        sectors = new ArrayList<DoomSector>(inSectors);
        lineSides = new ArrayList<DoomLineSide>(inLineSides);
        lines = new ArrayList<DoomLine>(inLines);
        lineSegments = new ArrayList<DoomBspLineSegment>(inLineSegments);
        leaves = new ArrayList<DoomBspLeaf>(inLeaves);
        nodes = new ArrayList<DoomBspNode>(inNodes);
        lineBlockGrid = inLineBlockGrid;
        sectorSightTable = inSectorSightTable;
    }

    /**
    The name of the marker lump of the map, such as E1M1 or MAP01
    */
    public String getName()
    {
        return name;
    }

    public DoomSkyBackground getSkyBackground()
    {
        return skyBackground;
    }

    public ArrayList<Vector2Di> getVertices()
    {
        return vertices;
    }

    /**
    The smallest box that holds all the vertices of the map, or an empty box at the origin for a map without vertices
    */
    public Bounds2Di calculateVertexBounds()
    {
        if ( vertices.isEmpty() ) {
            return new Bounds2Di();
        }
        int minimumX = vertices.get(0).x();
        int minimumY = vertices.get(0).y();
        int maximumX = minimumX;
        int maximumY = minimumY;
        for ( int i = 1; i < vertices.size(); i++ ) {
            final Vector2Di vertex = vertices.get(i);
            minimumX = Math.min(minimumX, vertex.x());
            minimumY = Math.min(minimumY, vertex.y());
            maximumX = Math.max(maximumX, vertex.x());
            maximumY = Math.max(maximumY, vertex.y());
        }
        return new Bounds2Di(new Vector2Di(minimumX, minimumY), new Vector2Di(maximumX, maximumY));
    }

    public ArrayList<DoomSector> getSectors()
    {
        return sectors;
    }

    public ArrayList<DoomLineSide> getLineSides()
    {
        return lineSides;
    }

    public ArrayList<DoomLine> getLines()
    {
        return lines;
    }

    public ArrayList<DoomBspLineSegment> getLineSegments()
    {
        return lineSegments;
    }

    public ArrayList<DoomBspLeaf> getLeaves()
    {
        return leaves;
    }

    public ArrayList<DoomBspNode> getNodes()
    {
        return nodes;
    }

    public DoomLineBlockGrid getLineBlockGrid()
    {
        return lineBlockGrid;
    }

    public DoomSectorSightTable getSectorSightTable()
    {
        return sectorSightTable;
    }

    /**
    The sector of the front side (0) or of the back side (1) of a line, or NO_SECTOR when it has not that side
    */
    public int getLineSector(int line, int side)
    {
        final DoomLine l = lines.get(line);
        return l.hasSide(side) ? lineSides.get(l.getSide(side)).getSector() : NO_SECTOR;
    }

    /**
    The sector in front of a line segment: the one of the side of its line that it runs along
    */
    public int getLineSegmentFrontSector(int lineSegment)
    {
        final DoomBspLineSegment s = lineSegments.get(lineSegment);
        return getLineSector(s.getLine(), s.getSide());
    }

    /**
    The sector behind a line segment, or NO_SECTOR when its line has no side there
    */
    public int getLineSegmentBackSector(int lineSegment)
    {
        final DoomBspLineSegment s = lineSegments.get(lineSegment);
        return getLineSector(s.getLine(), s.getSide() ^ 1);
    }

    /**
    The sector of a leaf: the front sector of its first line segment
    */
    public int getLeafSector(int leaf)
    {
        return getLineSegmentFrontSector(leaves.get(leaf).getFirstLineSegment());
    }

    /**
    The leaf that holds a point, found by walking the BSP from its root.
    A point on a partition line goes to the left child.
    */
    public int leafAt(Vector2Di point)
    {
        // A map with a single leaf has no nodes
        if ( nodes.size() == 0 ) {
            return 0;
        }
        int child = nodes.size() - 1;
        while ( !DoomBspNode.isLeaf(child) ) {
            final DoomBspNode node = nodes.get(child);
            final Vector2Di relative = point.subtract(node.getPartitionOrigin());
            final Vector2Di direction = node.getPartitionDirection();
            // The sign of the cross product of the direction and the relative point
            final long cross = (long)direction.x() * relative.y() - (long)direction.y() * relative.x();
            child = node.getChild(cross < 0 ? 0 : 1);
        }
        return DoomBspNode.indexOf(child);
    }
}
