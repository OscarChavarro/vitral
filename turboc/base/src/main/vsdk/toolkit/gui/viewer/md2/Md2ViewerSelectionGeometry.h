#ifndef __MD2_VIEWER_SELECTION_GEOM__
#define __MD2_VIEWER_SELECTION_GEOM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.h"

class Md2Mesh;
class Md2ViewerSelection;
class _Md2ViewerPose;

/**
What an MD2 viewer draws for a selection in the pose being shown: the
selected triangles, their edges, the labels of their vertices, a line that
describes the selection, its center, and the direction it faces.

The positions and the vertex normals interpolate the two key frames of the
pose as `Md2FrameBuilder` does, so the highlight stays on the animated model;
strips and fans are expanded into triangles with its windings.

It has no technology: the adapters of each graphics library draw it.

C++ port of Java's `vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionGeometry`.
C++ port notes: `build` gives a new geometry owned by the caller, and the
normal of a selection without area is told by `hasNormal` (Java: null).
The texts are UTF-8 (the separator is U+00B7, as in Java).
*/
class Md2ViewerSelectionGeometry {
public:
    /** Which strip or fan an OpenGL command is */
    class CommandList {
    private:
        BOOLEAN strip;
        int index;

    public:
        CommandList(BOOLEAN strip, int index);

        /** TRUE for a triangle strip, FALSE for a fan */
        BOOLEAN isStrip() const;

        /** The index in `glCmdVertIndexStrip` or `glCmdVertIndexFan` */
        int getIndex() const;
    };

    enum { MAX_COMMAND_LABELS = 16 };

private:
    ArrayList<float> triangles;
    ArrayList<float> edges;
    ArrayList<Md2ViewerCornerLabel> corners;
    String description;
    Vector3Dd center;
    Vector3Dd normal;
    BOOLEAN withNormal;

    Md2ViewerSelectionGeometry();

    /// BORROW: `meshRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Md2ViewerSelectionGeometry *triangle(const Md2Mesh *meshRef,
                                                const Md2ViewerSelection &selection,
                                                const _Md2ViewerPose &pose);
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Md2ViewerSelectionGeometry *command(const Md2Mesh *meshRef,
                                               const Md2ViewerSelection &selection,
                                               const _Md2ViewerPose &pose);
    /**
    @param triangleVertices the vertex indices of each triangle, three by three
    @param vertices the vertex indices whose mean is the center
    */
    /// OWN (return): new object; the caller deletes it.
    static Md2ViewerSelectionGeometry *of(const _Md2ViewerPose &pose,
                                          const ArrayList<int> &triangleVertices,
                                          const ArrayList<int> &vertices,
                                          const ArrayList<Md2ViewerCornerLabel> &corners,
                                          const String &description);
    /// BORROW: `triangleRef`, `pointsRef`: valid during the call; never deleted here.
    static Vector3Dd outerNormal(const _Md2ViewerPose &pose, const int triangleRef[3],
                                 const Vector3Dd pointsRef[3]);
    /// BORROW: `targetRef`: valid during the call; never deleted here.
    static void put(ArrayList<float> *targetRef, const Vector3Dd &p);
    static String join(const ArrayList<int> &values);

public:
    /** x, y, z of the three vertices of each selected triangle */
    const ArrayList<float> &getTriangles() const;

    /** x, y, z of the two ends of each edge, three edges per triangle */
    const ArrayList<float> &getEdges() const;

    /** The labels of the vertices; none for a command of many vertices */
    const ArrayList<Md2ViewerCornerLabel> &getCorners() const;

    /** The line of the HUD that describes the selection */
    const String &getDescription() const;

    /** The mean of the vertices of the selection */
    const Vector3Dd &getCenter() const;

    /** FALSE when the triangles of the selection have no area */
    BOOLEAN hasNormal() const;

    /**
    The unit vector the selection faces, from its center toward a viewer
    that sees its outer side; meaningful only when `hasNormal`.
    */
    const Vector3Dd &getNormal() const;

    /**
    @return the geometry of the selection in the current pose (new, owned by
    the caller), or NULL when the model has no frames
    */
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Md2ViewerSelectionGeometry *build(Md2Mesh *meshRef, const Md2ViewerSelection &selection);

    /**
    Which strip or fan an OpenGL command is: its kind and its index in the
    list of that kind.
    */
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    static CommandList commandList(const Md2Mesh *meshRef, int command);
};

#endif
