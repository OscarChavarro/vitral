#ifndef __DOOM_BSP_LEAF_PAINTER__
#define __DOOM_BSP_LEAF_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Camera;
class CameraRaySampler;
class DoomBspLeafBoundary;
class DoomMap;
class Gizmo2DDrawList;
class Gizmo3DDrawList;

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
Among the other leaves of a map (`alone` FALSE) the strokes are thin, without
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
`DoomBspLeafRenderer`s of each adapter (`OpenGL1DoomBspLeafRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspLeafPainter`.
*/
class DoomBspLeafPainter
{
  public:
    /// The thickness of the walls, of the openings and of the marks of a leaf alone, in pixels
    static const double WALL_WIDTH;
    static const double OPENING_WIDTH;
    static const double MARK_WIDTH;
    /// The thickness of the strokes among the other leaves, in pixels
    static const double THIN_WIDTH;
    /// The length of the marks, in pixels, and the longest one, as a part of its line segment
    static const double MARK_LENGTH;
    static const double MARK_PROPORTION;
    /// The length of a dash of an opening and of the gap after it, in pixels
    static const double DASH_LENGTH;
    /// The most dashes of an opening: longer ones when it would have more
    enum { MAXIMUM_DASHES = 256 };
    enum { FONT_SIZE = 20 };
    /// The distance from a stroke to its number, in pixels
    static const double LABEL_GAP;
    /// The smallest side of the box of a leaf on the screen, in pixels, to write its name among the other leaves
    static const double MINIMUM_NAMED_SIZE;
    /// The corner of the table of the HUD, the height of its rows and the size of its letters, in pixels
    enum { HUD_MARGIN = 24 };
    enum { HUD_TOP = 56 };
    enum { HUD_ROW_HEIGHT = 24 };
    enum { HUD_FONT_SIZE = 18 };

  private:
    static const ColorRgb YELLOW;
    static const ColorRgb CYAN;
    static const ColorRgb WHITE;

    // No instances
    DoomBspLeafPainter();

    static long countLineSegments(const DoomMap &map, long leafIndex);

    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static BOOLEAN isWideOnTheScreen(const DoomBspLeafBoundary &boundary, double height, Camera *cameraRef);

    /// BORROW: `outRef`, `cameraRef`: valid during the call; never deleted here.
    static void addLabel(Gizmo2DDrawList *outRef, const Vector2Dd &point, double height, Camera *cameraRef,
                         const String &text, const ColorRgb &color);

    /// BORROW: `outRef`, `trianglesRef`: valid during the call; never deleted here.
    static void addAll(Gizmo3DDrawList *outRef, ArrayList<Vector3Dd> *trianglesRef, const ColorRgb &color);

    /**
    The dashes of an edge, from its start, each one as long as the gap after it
    */
    /// BORROW: `trianglesRef`: valid during the call; never deleted here.
    static void addDashes(ArrayList<Vector3Dd> *trianglesRef, const Vector2Dd &start, const Vector2Dd &end,
                          double height, double width, const CameraRaySampler &view, double nearPlane);

    /**
    The mark of a line segment, from its middle into the leaf at its right
    */
    /// BORROW: `trianglesRef`: valid during the call; never deleted here.
    static void addMark(ArrayList<Vector3Dd> *trianglesRef, const Vector2Dd &start, const Vector2Dd &end,
                        double height, const CameraRaySampler &view, double nearPlane);

    /**
    The unit vector at the right of the direction from one point to another, where the leaf of a line segment is
    */
    static Vector2Dd rightOf(const Vector2Dd &start, const Vector2Dd &end);

    static Vector2Dd startOf(const DoomMap &map, long lineSegment);
    static Vector2Dd endOf(const DoomMap &map, long lineSegment);

  public:
    /**
    Adds the openings and then the walls of a leaf.
    @param outRef list that receives the triangles, in map units
    @param map the map of the leaf
    @param boundary the boundary of the leaf
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param alone whether the leaf is drawn alone, with wide strokes and marks, or among the other leaves
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintLeaf(Gizmo3DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary,
                          double height, const Camera &camera, BOOLEAN alone);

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
    /// BORROW: `outRef`, `cameraRef`: valid during the call; never deleted here.
    static void paintLabels(Gizmo2DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary,
                            double height, Camera *cameraRef, BOOLEAN alone);

    /**
    Writes the boundary of a leaf in the upper left corner of the view, a row under the other: the rows of getHudRows,
    the first one in white, those of its line segments in yellow and those of its openings in cyan.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintHud(Gizmo2DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary);

    /**
    As paintHud, with the row of a line segment of the leaf in white, as the first one, which the viewer of the line
    segments uses to point to the selected one
    @param selectedLineSegment the index of the line segment in DoomMap::getLineSegments(), or -1 for none
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintHud(Gizmo2DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary,
                         long selectedLineSegment);

    /**
    The rows of the table of a leaf: its name and its sector (`Sub sector s59, sector 29`), a row for each line segment
    (`seg 202: vertex 19 to 13, lineDef 50, back`), and a row for each opening (`opening: partition of node 56`, or
    `opening: box of the map`)
    */
    static ArrayList<String> getHudRows(const DoomMap &map, const DoomBspLeafBoundary &boundary);

    /**
    The height where the figure of a leaf is drawn: the floor of its sector, so that it is seen on the floor from the
    eyes of the player; 0 for a leaf without line segments
    */
    static double getFigureHeight(const DoomMap &map, long leaf);

    /**
    The name of a leaf, as the drawing of the tree shows it (DoomBspNodePainter::getChildName): `s` and its index
    */
    static String getName(long leaf);
};

#endif
