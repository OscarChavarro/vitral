#ifndef __DOOM_MAP_VERTEX_PAINTER__
#define __DOOM_MAP_VERTEX_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class Camera;
class DoomMapVertexColumn;
class Gizmo2DDrawList;
class Gizmo3DDrawList;

/**
Presents a vertex of a map of the Doom engine, which is a column of vertices of its 3D model (DoomMapVertexColumn): a
red point at each height, the edges of a white box around them, from the lowest one to the highest one, and the index
of the vertex in white beside the highest one, over the scene. Seen from above it is a white square with a red point
at its center and its index.

The box is getBoxSize wide: BOX_SIZE map units, or more in an orthogonal view that shows the map so small that the
square would be lost. A vertex drawn alone is emphasized: its points, lines and text are larger.

The backends that draw the lists are the `DoomMapVertexRenderer`s of each adapter (`OpenGL1DoomMapVertexRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomMapVertexPainter`.
*/
class DoomMapVertexPainter {
public:
    /// The width of a box, in map units
    static const double BOX_SIZE;
    /// The least width of a box in an orthogonal view, in pixels
    static const double MINIMUM_BOX_PIXELS;
    static const double POINT_SIZE;
    static const double EMPHASIZED_POINT_SIZE;
    static const double LINE_WIDTH;
    static const double EMPHASIZED_LINE_WIDTH;
    enum { FONT_SIZE = 11 };
    enum { EMPHASIZED_FONT_SIZE = 22 };
    /// The distance from the box to its index, in pixels
    static const double LABEL_GAP;
    enum { NOTE_FONT_SIZE = 16 };
    /// The distance from a vertex to its note, in pixels
    static const double NOTE_GAP;

private:
    static const double POINT_DEPTH_BIAS;
    static const double LINE_DEPTH_BIAS;

public:
    /**
    The width of the boxes for a camera, in map units
    */
    static double getBoxSize(const Camera& camera);

    /**
    Adds the box of a column.
    @param outRef list that receives the edges, in map units
    @param boxSize the width of the box, in map units
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintBox(Gizmo3DDrawList* outRef,
                         const DoomMapVertexColumn& column, double boxSize,
                         BOOLEAN emphasized);

    /**
    Adds the points of a column, one for each of its 3D vertices.
    @param outRef list that receives the points, in map units
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintPoints(Gizmo3DDrawList* outRef,
                            const DoomMapVertexColumn& column,
                            BOOLEAN emphasized);

    /**
    Adds the index of a column beside its highest vertex, or nothing when that
    vertex is out of the view.
    @param outRef list that receives the label, in pixels of the viewport from
    its upper left corner
    @param cameraRef the camera that shows the map, with its vectors updated
    @param boxSize the width of the box, in map units
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call; never deleted here.
    static void paintLabel(Gizmo2DDrawList* outRef,
                           const DoomMapVertexColumn& column, Camera* cameraRef,
                           double boxSize, BOOLEAN emphasized);

    /**
    Adds a note about a vertex of the 3D model, centered over it (under it
    near the top of the view) and moved to be whole inside the view, or
    nothing when the vertex is out of the view.
    @param outRef list that receives the note, in pixels of the viewport from
    its upper left corner
    @param position where the vertex is, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param measurerRef the measurer of the texts of the adapter
    */
    /// BORROW: `outRef`, `cameraRef`, `measurerRef`: valid during the call; never deleted here.
    static void paintNote(Gizmo2DDrawList* outRef, const Vector3Dd& position,
                          const String& text, Camera* cameraRef,
                          const InputGizmo2DPainter::TextMeasurer* measurerRef);
};

#endif
