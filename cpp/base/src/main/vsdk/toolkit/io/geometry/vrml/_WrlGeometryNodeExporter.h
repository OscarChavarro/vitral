#ifndef __WRL_GEOMETRY_NODE_EXPORTER__
#define __WRL_GEOMETRY_NODE_EXPORTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

class Geometry;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidVertex;

/**
VITRAL geometry as VRML geometry nodes (clause 6), the inverse of
`_WrlGeometryNodeImporter`:

- `Sphere`, `Box`, `Cone` with equal radii (`Cylinder`) or with a zero
  top radius (`Cone`), each with the map between the conventions of the
  two primitives;
- `TriangleMesh`, `QuadMesh` and `PolygonMesh` as `IndexedFaceSet`;
- `ElevationGridSurface`, `ExtrusionSurface`, `PolylineSet` and
  `PointCloud` as `ElevationGrid`, `Extrusion`, `IndexedLineSet` and
  `PointSet`;
- any other geometry as an `IndexedFaceSet` of the polygons of its
  boundary representation, or of its triangles.

Private to the package: `WrlSceneExporter` uses it. The nodes go to the
list of the document being built.
*/
class _WrlGeometryNodeExporter {
  private:
    bool omittingDefaults;
    /// BORROW: node list of the `WrlSceneExporter` that holds this object; must outlive it; never
    /// deleted here.
    java::ArrayList<WrlNode *> *nodesRef;

    static java::ArrayList<double> numbersOf(const java::ArrayList<Vector3Dd> &vectors);
    static java::ArrayList<double> numbersOf(const java::ArrayList<Vector2Dd> &vectors);
    static java::ArrayList<double> numbersOf(const java::ArrayList<ColorRgb> &colors);
    static java::ArrayList<double> indexesOf(const java::ArrayList<java::ArrayList<int> > &lists);
    static java::ArrayList<Vector3Dd> mapped(const java::ArrayList<Vector3Dd> &points, const Matrix4x4d &map);

    /// BORROW: `geometryRef`, `pointsRef`, `facesRef`, `closedRef`: valid during the call; never
    /// deleted here.
    static bool polygonsOf(Geometry *geometryRef, java::ArrayList<Vector3Dd> *pointsRef,
        java::ArrayList<java::ArrayList<int> > *facesRef, bool *closedRef);
    /// BORROW: `solidRef`, `pointsRef`, `facesRef`: valid during the call; never deleted here.
    static void addBrepPolygons(PolyhedralBoundedSolid *solidRef, java::ArrayList<Vector3Dd> *pointsRef,
        java::ArrayList<java::ArrayList<int> > *facesRef);
    /// BORROW: `faceRef`, `pointsRef`, `facesRef`, `indexesRef`: valid during the call; never
    /// deleted here.
    static void addTriangulatedFace(_PolyhedralBoundedSolidFace *faceRef, java::ArrayList<Vector3Dd> *pointsRef,
        java::ArrayList<java::ArrayList<int> > *facesRef,
        java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef);
    /// ARENA: `vertexRef`: vertex of the `verticesList` of the solid; also a key of the indexes
    /// during the export.
    /// BORROW: `pointsRef`, `indexesRef`: valid during the call; never deleted here.
    static int indexOf(const _PolyhedralBoundedSolidVertex *vertexRef, java::ArrayList<Vector3Dd> *pointsRef,
        java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef);

    /// A Coordinate, Normal, Color or TextureCoordinate node; nullptr for no values
    /// BORROW: `typeRef`, `fieldRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *valuesNode(const char *typeRef, const char *fieldRef, const java::ArrayList<double> &values);
    /// ARENA (return): node of the `nodes` list; deleted with the exported document.
    const WrlNode *faceSetNode(
        const java::ArrayList<double> &points,
        const java::ArrayList<java::ArrayList<int> > &faces,
        const java::ArrayList<double> &normals,
        const java::ArrayList<double> &colors,
        const java::ArrayList<double> &uvs,
        bool convex,
        bool solid,
        double creaseAngle);
    /// ARENA (return): node of the `nodes` list; deleted with the exported document.
    const WrlNode *lineSetNode(
        const java::ArrayList<Vector3Dd> &points,
        const java::ArrayList<java::ArrayList<int> > &polylines,
        const java::ArrayList<ColorRgb> &colors,
        bool colorPerVertex);
    /// ARENA (return): node of the `nodes` list; deleted with the exported document.
    const WrlNode *pointSetNode(const java::ArrayList<Vector3Dd> &points, const java::ArrayList<ColorRgb> &colors);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *polygonsNode(Geometry *geometryRef, const Matrix4x4d &map);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *meshNode(Geometry *geometryRef);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document.
    const WrlNode *elevationGridNode(Geometry *geometryRef);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document.
    const WrlNode *extrusionNode(Geometry *geometryRef);

  public:
    /// BORROW: `nodesRef`: node list of the `WrlSceneExporter` that holds this object; must outlive
    /// it; never deleted here.
    _WrlGeometryNodeExporter(bool omittingDefaults, java::ArrayList<WrlNode *> *nodesRef);
    _WrlGeometryNodeExporter(const _WrlGeometryNodeExporter &) = delete;
    _WrlGeometryNodeExporter &operator=(const _WrlGeometryNodeExporter &) = delete;

    /**
    The node of a geometry.
    @param localRef takes the VITRAL geometry to the VRML node: the shape is
    placed by the body placement times its inverse
    @param lossesRef what the node cannot keep
    @return nullptr when the geometry has no node and no polygons
    */
    /// BORROW: `geometryRef`, `localRef`, `lossesRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *exportGeometry(Geometry *geometryRef, Matrix4x4d *localRef, java::ArrayList<java::String> *lossesRef);

    /**
    The geometry already placed, for a placement that a Transform cannot
    give (one with a reflection): lines and points keep their node, any
    other geometry is written as its polygons, without normals, colors
    or texture coordinates.
    @return nullptr when the geometry has no polygons
    */
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *exportPlaced(Geometry *geometryRef, const Matrix4x4d &placement);
};

#endif
