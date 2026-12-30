package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafBoundary;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

/**
Presents a leaf of the BSP of a map of the Doom engine (DoomBspLeaf, a sub
sector) as a figure of the XY plane at a height of the map, from its boundary
(DoomBspLeafBoundary):

- its openings, the edges of its convex polygon on the partition lines of the
  nodes above it, where no wall is, as cyan dashes;
- its walls, its line segments from their start to their end vertex, in
  yellow, each one with a short mark from its middle into the leaf, which is
  at the right of the line segment.

A leaf alone has wide strokes, the number of each line segment inside it near
the line segment, in yellow, the node of each opening inside it near the
opening (`node 56`), in cyan, and its name (`s59`) at its center, in white.
Among the other leaves of a map (`alone` false) the strokes are thin, without
marks, and the name is written only when the leaf is wide enough on the
screen.

paintHud writes the boundary of a leaf alone in the upper left corner of the
view: its name and its sector, a row for each line segment (its vertices, its
line and the side of the line it runs along) and a row for each opening (its
node).

Every stroke is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says, and the openings go before the walls, so
that a backend that draws them without the depth test, in their order, puts
the walls over the openings. The backends that draw the lists are the
`DoomBspLeafRenderer`s of each adapter (`WebGLDoomBspLeafRenderer`...).
*/
public class DoomBspLeafPainter
{
    /** The thickness of the walls, of the openings and of the marks of a leaf alone, in pixels */
    public static final double WALL_WIDTH = 5.0;
    public static final double OPENING_WIDTH = 3.0;
    public static final double MARK_WIDTH = 3.0;
    /** The thickness of the strokes among the other leaves, in pixels */
    public static final double THIN_WIDTH = 1.5;
    /** The length of the marks, in pixels, and the longest one, as a part of its line segment */
    public static final double MARK_LENGTH = 12.0;
    public static final double MARK_PROPORTION = 0.4;
    /** The length of a dash of an opening and of the gap after it, in pixels */
    public static final double DASH_LENGTH = 10.0;
    /** The most dashes of an opening: longer ones when it would have more */
    public static final int MAXIMUM_DASHES = 256;
    public static final int FONT_SIZE = 20;
    /** The distance from a stroke to its number, in pixels */
    public static final double LABEL_GAP = 8.0;
    /** The smallest side of the box of a leaf on the screen, in pixels, to write its name among the other leaves */
    public static final double MINIMUM_NAMED_SIZE = 48.0;
    /** The corner of the table of the HUD, the height of its rows and the size of its letters, in pixels */
    public static final int HUD_MARGIN = 24;
    public static final int HUD_TOP = 56;
    public static final int HUD_ROW_HEIGHT = 24;
    public static final int HUD_FONT_SIZE = 18;
    private static final ColorRgb YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static final ColorRgb CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);

    private DoomBspLeafPainter()
    {
    }

    /**
    Adds the openings and then the walls of a leaf.
    @param outRef list that receives the triangles, in map units
    @param map the map of the leaf
    @param boundary the boundary of the leaf
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param alone whether the leaf is drawn alone, with wide strokes and marks, or among the other leaves
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintLeaf(Gizmo3DDrawList outRef, DoomMap map, DoomBspLeafBoundary boundary, double height,
                                 Camera cameraRef, boolean alone)
    {
        final CameraRaySampler view = new CameraRaySampler(cameraRef);
        final double near = cameraRef.getNearPlaneDistance();
        final ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();

        for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
            if ( !boundary.isWall(i) ) {
                addDashes(triangles, boundary.getEdgeStart(i), boundary.getEdgeEnd(i), height,
                    alone ? OPENING_WIDTH : THIN_WIDTH, view, near);
            }
        }
        addAll(outRef, triangles, CYAN);

        final DoomBspLeaf leaf = map.getLeaves().get(boundary.getLeaf());
        for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
            final int index = leaf.getFirstLineSegment() + i;
            if ( index >= map.getLineSegments().size() ) {
                break;
            }
            final Vector2Dd start = startOf(map, index);
            final Vector2Dd end = endOf(map, index);
            DoomBspNodePainter.addBand(triangles, start, end, height, alone ? WALL_WIDTH : THIN_WIDTH, true, view,
                near);
            if ( alone ) {
                addMark(triangles, start, end, height, view, near);
            }
        }
        addAll(outRef, triangles, YELLOW);
    }

    /**
    Adds the name of a leaf at its center, and for a leaf alone the numbers of its line segments and the nodes of its
    openings, or nothing for what is out of the view.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param map the map of the leaf
    @param boundary the boundary of the leaf
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param alone whether the leaf is drawn alone, or among the other leaves, where only a wide one has its name
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintLabels(Gizmo2DDrawList outRef, DoomMap map, DoomBspLeafBoundary boundary, double height,
                                   Camera cameraRef, boolean alone)
    {
        if ( boundary.getEdgeCount() == 0 || (!alone && !isWideOnTheScreen(boundary, height, cameraRef)) ) {
            return;
        }
        addLabel(outRef, boundary.getCenter(), height, cameraRef, getName(boundary.getLeaf()), WHITE);
        if ( !alone ) {
            return;
        }
        final CameraRaySampler view = new CameraRaySampler(cameraRef);
        final double near = cameraRef.getNearPlaneDistance();
        final DoomBspLeaf leaf = map.getLeaves().get(boundary.getLeaf());
        for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
            final int index = leaf.getFirstLineSegment() + i;
            if ( index >= map.getLineSegments().size() ) {
                break;
            }
            final Vector2Dd start = startOf(map, index);
            final Vector2Dd end = endOf(map, index);
            final Vector2Dd middle = start.add(end).multiply(0.5);
            final double distance = (MARK_LENGTH + LABEL_GAP + FONT_SIZE / 2.0) *
                DoomBspNodePainter.unitsPerPixel(middle, height, view, near);
            addLabel(outRef, middle.add(rightOf(start, end).multiply(distance)), height, cameraRef,
                Integer.toString(index), YELLOW);
        }
        for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
            if ( boundary.isWall(i) || boundary.getEdgePartitionNode(i) == DoomBspTree.NO_NODE ) {
                continue;
            }
            final Vector2Dd start = boundary.getEdgeStart(i);
            final Vector2Dd end = boundary.getEdgeEnd(i);
            final Vector2Dd middle = start.add(end).multiply(0.5);
            final double distance = (LABEL_GAP + FONT_SIZE / 2.0) *
                DoomBspNodePainter.unitsPerPixel(middle, height, view, near);
            // The polygon goes counterclockwise, so the inside of an edge is at its left
            addLabel(outRef, middle.subtract(rightOf(start, end).multiply(distance)), height, cameraRef,
                "node " + boundary.getEdgePartitionNode(i), CYAN);
        }
    }

    /**
    Writes the boundary of a leaf in the upper left corner of the view, a row under the other: the rows of getHudRows,
    the first one in white, those of its line segments in yellow and those of its openings in cyan.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintHud(Gizmo2DDrawList outRef, DoomMap map, DoomBspLeafBoundary boundary)
    {
        paintHud(outRef, map, boundary, -1);
    }

    /**
    As paintHud, with the row of a line segment of the leaf in white, as the first one, which the viewer of the line
    segments uses to point to the selected one
    @param selectedLineSegment the index of the line segment in DoomMap.getLineSegments(), or -1 for none
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintHud(Gizmo2DDrawList outRef, DoomMap map, DoomBspLeafBoundary boundary, int selectedLineSegment)
    {
        final ArrayList<String> rows = getHudRows(map, boundary);
        final int walls = countLineSegments(map, boundary.getLeaf());
        final int selectedRow = selectedLineSegment -
            map.getLeaves().get(boundary.getLeaf()).getFirstLineSegment() + 1;
        for ( int i = 0; i < rows.size(); i++ ) {
            final boolean white = i == 0 || (i == selectedRow && i <= walls);
            final ColorRgb color = white ? WHITE : (i <= walls ? YELLOW : CYAN);
            outRef.addOverlayLabel(HUD_MARGIN, HUD_TOP + (i + 1) * HUD_ROW_HEIGHT, rows.get(i), color, HUD_FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT);
        }
    }

    /**
    The rows of the table of a leaf: its name and its sector (`Sub sector s59, sector 29`), a row for each line segment
    (`seg 202: vertex 19 to 13, lineDef 50, back`), and a row for each opening (`opening: partition of node 56`, or
    `opening: box of the map`)
    */
    public static ArrayList<String> getHudRows(DoomMap map, DoomBspLeafBoundary boundary)
    {
        final ArrayList<String> rows = new ArrayList<String>();
        final int leafIndex = boundary.getLeaf();
        final DoomBspLeaf leaf = map.getLeaves().get(leafIndex);
        final int count = countLineSegments(map, leafIndex);
        rows.add("Sub sector " + getName(leafIndex) +
            (count > 0 ? ", sector " + map.getLeafSector(leafIndex) : ""));
        for ( int i = 0; i < count; i++ ) {
            final int index = leaf.getFirstLineSegment() + i;
            final DoomBspLineSegment seg = map.getLineSegments().get(index);
            rows.add("seg " + index + ": vertex " + seg.getStartVertex() + " to " + seg.getEndVertex() +
                ", lineDef " + seg.getLine() + ", " + (seg.getSide() == 0 ? "front" : "back"));
        }
        for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
            if ( !boundary.isWall(i) ) {
                final int node = boundary.getEdgePartitionNode(i);
                rows.add(node == DoomBspTree.NO_NODE ? "opening: box of the map" :
                    "opening: partition of node " + node);
            }
        }
        return rows;
    }

    /**
    The height where the figure of a leaf is drawn: the floor of its sector, so that it is seen on the floor from the
    eyes of the player; 0 for a leaf without line segments
    */
    public static double getFigureHeight(DoomMap map, int leaf)
    {
        if ( map.getLeaves().get(leaf).getLineSegmentCount() == 0 ) {
            return 0.0;
        }
        return map.getSectors().get(map.getLeafSector(leaf)).getFloorHeight();
    }

    /**
    The name of a leaf, as the drawing of the tree shows it (DoomBspNodePainter.getChildName): `s` and its index
    */
    public static String getName(int leaf)
    {
        return "s" + leaf;
    }

    private static int countLineSegments(DoomMap map, int leafIndex)
    {
        final DoomBspLeaf leaf = map.getLeaves().get(leafIndex);
        final int available = map.getLineSegments().size() - leaf.getFirstLineSegment();
        return Math.max(0, Math.min(leaf.getLineSegmentCount(), available));
    }

    /// BORROW: `cameraRef`: valid during the call.
    private static boolean isWideOnTheScreen(DoomBspLeafBoundary boundary, double height, Camera cameraRef)
    {
        double minimumX = Double.MAX_VALUE;
        double minimumY = Double.MAX_VALUE;
        double maximumX = -Double.MAX_VALUE;
        double maximumY = -Double.MAX_VALUE;
        for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
            final Vector2Dd corner = boundary.getEdgeStart(i);
            final Vector3Dd pixel = cameraRef.projectPoint(new Vector3Dd(corner.x(), corner.y(), height));
            if ( pixel == null ) {
                return false;
            }
            minimumX = Math.min(minimumX, pixel.x());
            minimumY = Math.min(minimumY, pixel.y());
            maximumX = Math.max(maximumX, pixel.x());
            maximumY = Math.max(maximumY, pixel.y());
        }
        return maximumX - minimumX >= MINIMUM_NAMED_SIZE && maximumY - minimumY >= MINIMUM_NAMED_SIZE;
    }

    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    private static void addLabel(Gizmo2DDrawList outRef, Vector2Dd point, double height, Camera cameraRef, String text,
                                 ColorRgb color)
    {
        final Vector3Dd pixel = cameraRef.projectPoint(new Vector3Dd(point.x(), point.y(), height));
        if ( pixel != null ) {
            outRef.addOverlayLabel(pixel.x(), pixel.y(), text, color, FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    /// BORROW: `outRef`, `trianglesRef`: valid during the call.
    private static void addAll(Gizmo3DDrawList outRef, ArrayList<Vector3Dd> trianglesRef, ColorRgb color)
    {
        if ( !trianglesRef.isEmpty() ) {
            outRef.addTriangles(trianglesRef.toArray(new Vector3Dd[0]), color, 1.0);
            trianglesRef.clear();
        }
    }

    /**
    The dashes of an edge, from its start, each one as long as the gap after it
    */
    /// BORROW: `trianglesRef`: valid during the call.
    private static void addDashes(ArrayList<Vector3Dd> trianglesRef, Vector2Dd start, Vector2Dd end, double height,
                                  double width, CameraRaySampler view, double near)
    {
        final double length = end.subtract(start).length();
        if ( length == 0.0 ) {
            return;
        }
        final Vector2Dd middle = start.add(end).multiply(0.5);
        final double dash = Math.max(DASH_LENGTH * DoomBspNodePainter.unitsPerPixel(middle, height, view, near),
            length / (2.0 * MAXIMUM_DASHES));
        final Vector2Dd along = end.subtract(start).multiply(1.0 / length);
        for ( double from = 0.0; from < length; from += 2.0 * dash ) {
            DoomBspNodePainter.addBand(trianglesRef, start.add(along.multiply(from)),
                start.add(along.multiply(Math.min(length, from + dash))), height, width, false, view, near);
        }
    }

    /**
    The mark of a line segment, from its middle into the leaf at its right
    */
    /// BORROW: `trianglesRef`: valid during the call.
    private static void addMark(ArrayList<Vector3Dd> trianglesRef, Vector2Dd start, Vector2Dd end, double height,
                                CameraRaySampler view, double near)
    {
        final double length = end.subtract(start).length();
        if ( length == 0.0 ) {
            return;
        }
        final Vector2Dd middle = start.add(end).multiply(0.5);
        final double markLength = Math.min(MARK_LENGTH * DoomBspNodePainter.unitsPerPixel(middle, height, view, near),
            MARK_PROPORTION * length);
        DoomBspNodePainter.addBand(trianglesRef, middle, middle.add(rightOf(start, end).multiply(markLength)), height,
            MARK_WIDTH, false, view, near);
    }

    /**
    The unit vector at the right of the direction from one point to another, where the leaf of a line segment is
    */
    private static Vector2Dd rightOf(Vector2Dd start, Vector2Dd end)
    {
        final Vector2Dd direction = end.subtract(start);
        final double length = direction.length();
        return length == 0.0 ? new Vector2Dd(0.0, 0.0) :
            new Vector2Dd(direction.y() / length, -direction.x() / length);
    }

    private static Vector2Dd startOf(DoomMap map, int lineSegment)
    {
        final Vector2Di vertex = map.getVertices().get(map.getLineSegments().get(lineSegment).getStartVertex());
        return new Vector2Dd(vertex.x(), vertex.y());
    }

    private static Vector2Dd endOf(DoomMap map, int lineSegment)
    {
        final Vector2Di vertex = map.getVertices().get(map.getLineSegments().get(lineSegment).getEndVertex());
        return new Vector2Dd(vertex.x(), vertex.y());
    }
}
