#ifndef __WRL_GEOMETRY_NODE_EXPORTER__
#define __WRL_GEOMETRY_NODE_EXPORTER__

#include "vsdk/toolkit/common/VSDK.h"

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
    BOOLEAN omittingDefaults;
    /// BORROW: node list of the `WrlSceneExporter` that holds this object; must outlive it; never
    /// deleted here.
    ArrayList<WrlNode *> *nodesRef;

    static ArrayList<double> numbersOf(const ArrayList<Vector3Dd> &vectors);
    static ArrayList<double> numbersOf(const ArrayList<Vector2Dd> &vectors);
    static ArrayList<double> numbersOf(const ArrayList<ColorRgb> &colors);
    static ArrayList<double> indexesOf(const ArrayList<ArrayList<int> > &lists);
    static ArrayList<Vector3Dd> mapped(const ArrayList<Vector3Dd> &points, const Matrix4x4d &map);

    /// BORROW: `geometryRef`, `pointsRef`, `facesRef`, `closedRef`: valid during the call; never
    /// deleted here.
    static BOOLEAN polygonsOf(Geometry *geometryRef, ArrayList<Vector3Dd> *pointsRef,
        ArrayList<ArrayList<int> > *facesRef, BOOLEAN *closedRef);
    /// BORROW: `solidRef`, `pointsRef`, `facesRef`: valid during the call; never deleted here.
    static void addBrepPolygons(PolyhedralBoundedSolid *solidRef, ArrayList<Vector3Dd> *pointsRef,
        ArrayList<ArrayList<int> > *facesRef);
    /// BORROW: `faceRef`, `pointsRef`, `facesRef`, `indexesRef`: valid during the call; never
    /// deleted here.
    static void addTriangulatedFace(_PolyhedralBoundedSolidFace *faceRef, ArrayList<Vector3Dd> *pointsRef,
        ArrayList<ArrayList<int> > *facesRef,
        HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef);
    /// ARENA: `vertexRef`: vertex of the `verticesList` of the solid; also a key of the indexes
    /// during the export.
    /// BORROW: `pointsRef`, `indexesRef`: valid during the call; never deleted here.
    static int indexOf(const _PolyhedralBoundedSolidVertex *vertexRef, ArrayList<Vector3Dd> *pointsRef,
        HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef);

    /// A Coordinate, Normal, Color or TextureCoordinate node; nullptr for no values
    /// BORROW: `typeRef`, `fieldRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document; may be null.
    const WrlNode *valuesNode(const char *typeRef, const char *fieldRef, const ArrayList<double> &values);
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document.
    const WrlNode *faceSetNode(
        const ArrayList<double> &points,
        const ArrayList<ArrayList<int> > &faces,
        const ArrayList<double> &normals,
        const ArrayList<double> &colors,
        const ArrayList<double> &uvs,
        BOOLEAN convex,
        BOOLEAN solid,
        double creaseAngle);
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document.
    const WrlNode *lineSetNode(
        const ArrayList<Vector3Dd> &points,
        const ArrayList<ArrayList<int> > &polylines,
        const ArrayList<ColorRgb> &colors,
        BOOLEAN colorPerVertex);
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document.
    const WrlNode *pointSetNode(const ArrayList<Vector3Dd> &points, const ArrayList<ColorRgb> &colors);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document; may be null.
    const WrlNode *polygonsNode(Geometry *geometryRef, const Matrix4x4d &map);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document; may be null.
    const WrlNode *meshNode(Geometry *geometryRef);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document.
    const WrlNode *elevationGridNode(Geometry *geometryRef);
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document.
    const WrlNode *extrusionNode(Geometry *geometryRef);

  public:
    /// BORROW: `nodesRef`: node list of the `WrlSceneExporter` that holds this object; must outlive
    /// it; never deleted here.
    _WrlGeometryNodeExporter(BOOLEAN omittingDefaults, ArrayList<WrlNode *> *nodesRef);
  private:
    _WrlGeometryNodeExporter(const _WrlGeometryNodeExporter &);
    _WrlGeometryNodeExporter &operator=(const _WrlGeometryNodeExporter &);
  public:

    /**
    The node of a geometry.
    @param localRef takes the VITRAL geometry to the VRML node: the shape is
    placed by the body placement times its inverse
    @param lossesRef what the node cannot keep
    @return nullptr when the geometry has no node and no polygons
    */
    /// BORROW: `geometryRef`, `localRef`, `lossesRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document; may be null.
    const WrlNode *exportGeometry(Geometry *geometryRef, Matrix4x4d *localRef, ArrayList<String> *lossesRef);

    /**
    The geometry already placed, for a placement that a Transform cannot
    give (one with a reflection): lines and points keep their node, any
    other geometry is written as its polygons, without normals, colors
    or texture coordinates.
    @return nullptr when the geometry has no polygons
    */
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodesRef` list; deleted with the exported document; may be null.
    const WrlNode *exportPlaced(Geometry *geometryRef, const Matrix4x4d &placement);
};

#endif
