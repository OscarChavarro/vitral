#ifndef __PLYHDRL_BNDD_SLD_SHADING__
#define __PLYHDRL_BNDD_SLD_SHADING__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Light;
class PolyhedralBoundedSolid;
class SimpleMaterial;
class _PolyhedralBoundedSolidFace;

/**
Normals and colors of the triangles that present the faces of a
`PolyhedralBoundedSolid` (the adapters tessellate each face into
triangles, i.e. with the GLU polygon tessellator):

- `isShadedFace`/`calculateFaceNormal`: the faces drawn as surfaces (not
  degenerate, with a containing plane) and their unit normals.
- `buildSmoothedVertexNormals`/`resolveVertexNormal`: smooth (Gouraud and
  Phong) shading averages, at each vertex, the normals of the faces around it
  that are within a threshold angle of the face being drawn; vertices are
  identified by their coordinates, quantized by `VERTEX_KEY_QUANTIZATION`.
- `buildFlatShadedTriangles`/`evaluateFlatColor`: flat shading gives each
  triangle one color, lit at its centroid by the Phong model (ambient,
  diffuse and specular terms, the normal turned to the viewer, the result
  clamped to [0, 1]).

C++ counterpart of Java's `vsdk.toolkit.render.PolyhedralBoundedSolidShading`.
C++ port notes: Java's nullable arguments are pointers (a null map in
`resolveVertexNormal`, null lights and camera position in the flat
shading); the arrays and matrices of `buildFlatShadedTriangles` and the
material are references (never null in C++).
*/
class PolyhedralBoundedSolidShading {
public:
    /// Normals of the faces around each vertex, by `vertexKey`
    typedef HashMap<String, ArrayList<Vector3Dd> >
        VertexNormals;

    /// Coordinates are rounded to multiples of 1 / VERTEX_KEY_QUANTIZATION
    static const double VERTEX_KEY_QUANTIZATION;

    /**
    @return TRUE if the face is drawn as a surface: it is not degenerate (see
    `_PolyhedralBoundedSolidFaceValidator::isSurfaceDegenerate`) and has a
    containing plane
    */
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static BOOLEAN isShadedFace(_PolyhedralBoundedSolidFace* faceRef);

    /**
    @return the unit normal of the containing plane of a shaded face
    */
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static Vector3Dd calculateFaceNormal(_PolyhedralBoundedSolidFace* faceRef);

    /**
    @return the key of a vertex: its quantized coordinates, as "x,y,z"
    */
    static String vertexKey(double x, double y, double z);

    /**
    @param solidRef a solid
    @return for each vertex key (see `vertexKey`), the unit normals of the
    shaded faces with a non null normal whose loops pass through the vertex,
    once per pass, in the order of the faces
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static VertexNormals buildSmoothedVertexNormals(
        PolyhedralBoundedSolid* solidRef);

    /**
    @param vertexNormalsRef normals of `buildSmoothedVertexNormals`, or null for
    flat normals
    @param fallback unit normal of the face being drawn
    @param smoothingThresholdDegrees largest angle between the face and the
    faces averaged with it (clamped to [0, 180])
    @return the normalized sum of the normals at the vertex within the
    threshold of the fallback, or the fallback if there are none
    */
    /// BORROW: `vertexNormalsRef`: valid during the call; never deleted here.
    static Vector3Dd resolveVertexNormal(const VertexNormals* vertexNormalsRef,
                                         double x, double y, double z,
                                         const Vector3Dd& fallback,
                                         double smoothingThresholdDegrees);

    /**
    Triangles with one color each.
    */
    class FlatShadedTriangles {
    public:
        FlatShadedTriangles(const ArrayList<float>& positions,
                            const ArrayList<float>& colors);

        /** @return x, y, z of each vertex */
        const ArrayList<float>& getPositions() const;

        /** @return r, g, b of each vertex */
        const ArrayList<float>& getColors() const;

    private:
        ArrayList<float> positions;
        ArrayList<float> colors;
    };

    /**
    @param positions x, y, z, w of each vertex, three per triangle
    @param normals x, y, z of each vertex (the first one of each triangle is
    used)
    @param modelMatrix transformation from solid space to world space
    @param modelMatrixInverseTranspose transformation of the normals
    @param material material of the solid
    @param lightsRef lights of the scene, or null
    @param cameraPositionRef viewer position, or null to look along -z
    @return the triangles, each with the color of `evaluateFlatColor` at its
    centroid; none if there is not a triangle
    */
    /// BORROW: `lightsRef`, `cameraPositionRef`: valid during the call; never deleted here.
    static FlatShadedTriangles buildFlatShadedTriangles(
        const ArrayList<float>& positions,
        const ArrayList<float>& normals,
        const Matrix4x4d& modelMatrix,
        const Matrix4x4d& modelMatrixInverseTranspose,
        const SimpleMaterial& material,
        const ArrayList<Light*>* lightsRef,
        const Vector3Dd* cameraPositionRef);

    /**
    @return the Phong color of a point: the ambient color of the material
    plus, for each light, its emission times the diffuse color times n.l and
    times the specular color times (r.v)^phongExponent, with the normal n
    turned to the viewer; each channel clamped to [0, 1]
    */
    /// BORROW: `lightsRef`, `cameraPositionRef`: valid during the call; never deleted here.
    static ColorRgb evaluateFlatColor(const Vector3Dd& pointGlobal,
                                      const Vector3Dd& normalGlobal,
                                      const SimpleMaterial& material,
                                      const ArrayList<Light*>* lightsRef,
                                      const Vector3Dd* cameraPositionRef);

private:
    PolyhedralBoundedSolidShading();

    // C++ port note: a double holding the integer, as Turbo C++ 3.0 takes
    // `long long` as a 32 bit `long`
    static double quantize(double value);
    static double clamp01(double value);
};

#endif
