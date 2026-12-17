package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Bounds2Di;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector2Di;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspPartitionLine;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

/**
Presents a node of the BSP of a map of the Doom engine (DoomBspNode) as a
figure of the XY plane at a height of the map:

- a frame around each of the boxes of its children (`rightBounds` and
  `leftBounds`), with its side and its child inside its upper left corner
  (`right: 258`, `left: s59`, named as getChildName names them),
  of the color of the box of that child in the drawing of the tree
  (DoomBspTreeLayout.getChildColor), or yellow without it;
- its partition line in cyan, clipped to a window (DoomBspPartitionLine);
- a magenta arrow from `partitionOrigin` to `partitionOrigin +
  partitionDirection`, with a flat triangular head;
- a magenta square at `partitionOrigin`, with the number of the node beside it
  in white, followed by `(root)` for the root of the tree.

Every part is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says, and they are added in that order, so that
a backend that draws them without the depth test, in their order, puts each
one over the ones before it.

The backends that draw the lists are the `DoomBspNodeRenderer`s of each
adapter (`WebGLDoomBspNodeRenderer`...).
*/
public final class DoomBspNodePainter
{
    /// The side of the square of the origin, in pixels
    public static final double ORIGIN_SIZE = 14.0;
    /// The thickness of the arrow, of the partition line and of the frames, in pixels
    public static final double ARROW_WIDTH = 4.0;
    public static final double PARTITION_WIDTH = 2.0;
    public static final double FRAME_WIDTH = 2.0;
    /// The length and the width of the head of the arrow, in pixels
    public static final double HEAD_LENGTH = 28.0;
    public static final double HEAD_WIDTH = 20.0;
    /// The longest head, as a part of the length of the arrow, so that a short arrow keeps a shaft
    public static final double HEAD_PROPORTION = 0.5;
    public static final int FONT_SIZE = 22;
    /// The distance from the square to the number of the node, and from a corner of a frame to its word, in pixels
    public static final double LABEL_GAP = 8.0;
    private static final ColorRgb YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static final ColorRgb CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static final ColorRgb MAGENTA = new ColorRgb(1.0, 0.0, 1.0);
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);

    private DoomBspNodePainter()
    {
    }

    /**
    Adds the frames, the partition line, the arrow and the square of a node, in that order.
    @param out list that receives the triangles, in map units
    @param partition the part of the partition line to draw, or null for none
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param rightColor the color of the frame of the right child, or null for yellow
    @param leftColor the color of the frame of the left child, or null for yellow
    */
    public static void paintNode(Gizmo3DDrawList out, DoomBspNode node, DoomBspPartitionLine partition,
                                 double height, Camera camera, ColorRgb rightColor, ColorRgb leftColor)
    {
        final CameraRaySampler view = new CameraRaySampler(camera);
        final double near = camera.getNearPlaneDistance();
        final ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();

        addFrame(triangles, node.getRightBounds(), height, view, near);
        addAll(out, triangles, orYellow(rightColor));
        addFrame(triangles, node.getLeftBounds(), height, view, near);
        addAll(out, triangles, orYellow(leftColor));

        if ( partition != null ) {
            addBand(triangles, partition.getStart(), partition.getEnd(), height, PARTITION_WIDTH, false, view,
                near);
            addAll(out, triangles, CYAN);
        }

        addArrow(triangles, node, height, view, near);
        final Vector2Dd origin = toPoint(node.getPartitionOrigin());
        final double half = ORIGIN_SIZE / 2.0 * unitsPerPixel(origin, height, view, near);
        addQuadrilateral(triangles, height, new Vector2Dd(origin.x() - half, origin.y() - half),
            new Vector2Dd(origin.x() + half, origin.y() - half), new Vector2Dd(origin.x() + half, origin.y() + half),
            new Vector2Dd(origin.x() - half, origin.y() + half));
        addAll(out, triangles, MAGENTA);
    }

    /**
    Adds the number of the node beside its square and the words of its frames, or nothing for what is out of the view.
    @param out list that receives the labels, in pixels of the viewport from its upper left corner
    @param index the index of the node among the nodes of its map
    @param root whether the node is the root of the tree of its map (DoomBspTree)
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param rightColor the color of the word of the right child, or null for yellow
    @param leftColor the color of the word of the left child, or null for yellow
    */
    public static void paintLabels(Gizmo2DDrawList out, int index, boolean root, DoomBspNode node, double height,
                                   Camera camera, ColorRgb rightColor, ColorRgb leftColor)
    {
        final Vector2Di origin = node.getPartitionOrigin();
        final Vector3Dd pixel = camera.projectPoint(new Vector3Dd(origin.x(), origin.y(), height));
        if ( pixel != null ) {
            out.addOverlayLabel(pixel.x() + ORIGIN_SIZE / 2.0 + LABEL_GAP, pixel.y() + FONT_SIZE / 2.0,
                getName(index, root), WHITE, FONT_SIZE, Gizmo2DDrawList.Alignment.LOWER_LEFT);
        }
        addFrameLabel(out, node.getRightBounds(), "right: " + getChildName(node.getRightChild()),
            orYellow(rightColor), height, camera);
        addFrameLabel(out, node.getLeftBounds(), "left: " + getChildName(node.getLeftChild()),
            orYellow(leftColor), height, camera);
    }

    /**
    The number of a node, with `(root)` after it for the root
    */
    public static String getName(int index, boolean root)
    {
        return root ? index + " (root)" : Integer.toString(index);
    }

    /**
    The name of a child of a node, as the drawing of the tree shows it (DoomBspTreePainter): the index of a node
    (`258`), or `s` and the index of a sub sector (`s59`)
    @param child the value of `rightChild` or `leftChild`
    */
    public static String getChildName(int child)
    {
        return DoomBspNode.isLeaf(child) ? "s" + DoomBspNode.indexOf(child) : Integer.toString(child);
    }

    private static ColorRgb orYellow(ColorRgb color)
    {
        return color == null ? YELLOW : color;
    }

    private static void addFrameLabel(Gizmo2DDrawList out, Bounds2Di bounds, String text, ColorRgb color,
                                      double height, Camera camera)
    {
        final Vector3Dd corner =
            camera.projectPoint(new Vector3Dd(bounds.getMinimum().x(), bounds.getMaximum().y(), height));
        if ( corner != null ) {
            out.addOverlayLabel(corner.x() + LABEL_GAP, corner.y() + LABEL_GAP + FONT_SIZE, text, color,
                FONT_SIZE, Gizmo2DDrawList.Alignment.LOWER_LEFT);
        }
    }

    private static void addAll(Gizmo3DDrawList out, ArrayList<Vector3Dd> triangles, ColorRgb color)
    {
        out.addTriangles(triangles.toArray(new Vector3Dd[0]), color, 1.0);
        triangles.clear();
    }

    /**
    The four sides of a box, each one longer by half its width at both ends, so that the corners are closed
    */
    private static void addFrame(ArrayList<Vector3Dd> triangles, Bounds2Di bounds, double height,
                                 CameraRaySampler view, double near)
    {
        final Vector2Dd[] corners = new Vector2Dd[] {
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y()),
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y())
        };
        for ( int i = 0; i < 4; i++ ) {
            addBand(triangles, corners[i], corners[(i + 1) % 4], height, FRAME_WIDTH, true, view, near);
        }
    }

    /**
    The shaft and the flat head of the arrow, which ends at the end of the direction
    */
    private static void addArrow(ArrayList<Vector3Dd> triangles, DoomBspNode node, double height,
                                 CameraRaySampler view, double near)
    {
        final Vector2Dd origin = toPoint(node.getPartitionOrigin());
        final Vector2Dd tip = origin.add(toPoint(node.getPartitionDirection()));
        final double length = tip.subtract(origin).length();
        if ( length == 0.0 ) {
            return;
        }
        final Vector2Dd along = tip.subtract(origin).multiply(1.0 / length);
        final Vector2Dd across = new Vector2Dd(-along.y(), along.x());
        final double headLength =
            Math.min(HEAD_LENGTH * unitsPerPixel(tip, height, view, near), HEAD_PROPORTION * length);
        final double headHalfWidth = headLength * HEAD_WIDTH / HEAD_LENGTH / 2.0;
        final Vector2Dd base = tip.subtract(along.multiply(headLength));

        addBand(triangles, origin, base, height, ARROW_WIDTH, false, view, near);
        triangles.add(at(tip, height));
        triangles.add(at(base.add(across.multiply(headHalfWidth)), height));
        triangles.add(at(base.subtract(across.multiply(headHalfWidth)), height));
    }

    /**
    The two triangles of a band of the plane from one point to another, as wide in pixels at both ends as it is given
    @param capped whether the band goes beyond each point by half its width
    */
    private static void addBand(ArrayList<Vector3Dd> triangles, Vector2Dd from, Vector2Dd to, double height,
                                double width, boolean capped, CameraRaySampler view, double near)
    {
        final double length = to.subtract(from).length();
        if ( length == 0.0 ) {
            return;
        }
        final Vector2Dd along = to.subtract(from).multiply(1.0 / length);
        final Vector2Dd across = new Vector2Dd(-along.y(), along.x());
        final double fromHalf = width / 2.0 * unitsPerPixel(from, height, view, near);
        final double toHalf = width / 2.0 * unitsPerPixel(to, height, view, near);
        final Vector2Dd start = capped ? from.subtract(along.multiply(fromHalf)) : from;
        final Vector2Dd end = capped ? to.add(along.multiply(toHalf)) : to;

        addQuadrilateral(triangles, height, start.subtract(across.multiply(fromHalf)),
            end.subtract(across.multiply(toHalf)), end.add(across.multiply(toHalf)),
            start.add(across.multiply(fromHalf)));
    }

    private static void addQuadrilateral(ArrayList<Vector3Dd> triangles, double height, Vector2Dd a, Vector2Dd b,
                                         Vector2Dd c, Vector2Dd d)
    {
        triangles.add(at(a, height));
        triangles.add(at(b, height));
        triangles.add(at(c, height));
        triangles.add(at(a, height));
        triangles.add(at(c, height));
        triangles.add(at(d, height));
    }

    /**
    The map units of a pixel at a point of the plane: the same everywhere in an orthogonal view, and growing with the
    distance in a perspective one, never nearer than the near plane
    */
    private static double unitsPerPixel(Vector2Dd point, double height, CameraRaySampler view, double near)
    {
        final double pixel = view.getViewPlaneHeight() / Math.max(1.0, view.getViewportYSize());
        if ( view.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            return pixel;
        }
        final double depth = at(point, height).subtract(view.getEyePosition()).dotProduct(view.getFront());
        return pixel * Math.max(near, depth);
    }

    private static Vector2Dd toPoint(Vector2Di vector)
    {
        return new Vector2Dd(vector.x(), vector.y());
    }

    private static Vector3Dd at(Vector2Dd point, double height)
    {
        return new Vector3Dd(point.x(), point.y(), height);
    }
}
