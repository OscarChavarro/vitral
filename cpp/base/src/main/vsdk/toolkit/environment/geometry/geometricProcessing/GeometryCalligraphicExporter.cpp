#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurfaceGrid.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/processing/BezierPatchTessellator.h"

GeometryCalligraphicExporter::GeometryCalligraphicExporter()
{
}

namespace {

/// Exports the edges of a mesh, owned and deleted here
/// OWN: `mesh`: deleted by the callee.
/// OWN (return): new buffer; the caller deletes it.
template <class M>
Calligraphic3DBuffer* exportOwnedEdges(M* mesh)
{
    if ( mesh == nullptr ) {
        return nullptr;
    }
    /// OWN: new buffer; returned to the caller, who deletes it.
    Calligraphic3DBuffer* lines = GeometryCalligraphicExporter::exportEdges(*mesh);
    delete mesh;
    return lines;
}

}

Calligraphic3DBuffer*
GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(Geometry* geometryRef)
{
    if ( geometryRef == nullptr ) {
        return nullptr;
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( Curve* curveRef = dynamic_cast<Curve*>(geometryRef) ) {
        return curveRef->exportToCalligraphic3DBuffer();
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( ParametricBiCubicPatch* patchRef = dynamic_cast<ParametricBiCubicPatch*>(geometryRef) ) {
        return exportOwnedEdges(patchRef->exportToQuadMesh());
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( FunctionalExplicitSurface* surfaceRef = dynamic_cast<FunctionalExplicitSurface*>(geometryRef) ) {
        /// OWN: deleted in this function.
        QuadMesh* mesh = surfaceRef->exportToQuadMesh();
        return mesh != nullptr ? exportOwnedEdges(mesh) : nullptr;
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( SubdividedBezierPatch* patchRef = dynamic_cast<SubdividedBezierPatch*>(geometryRef) ) {
        /// OWN: deleted in this function.
        QuadMesh* mesh = BezierPatchTessellator::tessellateQuads(*patchRef,
            BEZIER_PATCH_STEPS, BEZIER_PATCH_STEPS);
        return mesh != nullptr ? exportOwnedEdges(mesh) : nullptr;
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( NurbsSurface* surfaceRef = dynamic_cast<NurbsSurface*>(geometryRef) ) {
        return exportGridLines(NurbsSurfaceGrid(*surfaceRef));
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( InfinitePlane* planeRef = dynamic_cast<InfinitePlane*>(geometryRef) ) {
        return exportToCalligraphic3DBuffer(*planeRef, Vector3Dd(0, 0, 0));
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( QuadMesh* meshRef = dynamic_cast<QuadMesh*>(geometryRef) ) {
        return exportEdges(*meshRef);
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( TriangleStripMesh* stripsRef = dynamic_cast<TriangleStripMesh*>(geometryRef) ) {
        /// OWN: deleted in this function.
        TriangleMesh* mesh = stripsRef->exportToTriangleMesh();
        return mesh != nullptr ? exportOwnedEdges(mesh) : nullptr;
    }

    TriangleMeshGroup meshes;
    if ( !GeometryTriangulator::exportToTriangleMeshGroup(geometryRef, meshes) ) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();
    for ( long i = 0; i < meshes.getMeshes().size(); i++ ) {
        TriangleMesh& mesh = meshes.getMeshes().get(i);
        addEdges(lines, mesh.getVertexPositions(), mesh.getTriangleIndexes(),
            mesh.getNumTriangles(), 3);
    }
    return lines;
}

Calligraphic3DBuffer*
GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(
    const InfinitePlane& plane, const Vector3Dd& near)
{
    /// OWN: deleted in this function.
    QuadMesh* mesh = plane.exportToQuadMesh(near, INFINITE_PLANE_SIZE,
        INFINITE_PLANE_TILES);
    return mesh != nullptr ? exportOwnedEdges(mesh) : nullptr;
}

Calligraphic3DBuffer*
GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(
    Md2Mesh& model, int frame)
{
    /// OWN: deleted in this function.
    TriangleMesh* mesh = model.exportToTriangleMesh(frame);
    return mesh != nullptr ? exportOwnedEdges(mesh) : nullptr;
}

Calligraphic3DBuffer*
GeometryCalligraphicExporter::exportGridLines(const NurbsSurfaceGrid& grid)
{
    /// OWN: returned to the caller.
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();

    for ( int i = 0; i < grid.getUCount(); i++ ) {
        for ( int j = 0; j < grid.getVCount(); j++ ) {
            if ( i + 1 < grid.getUCount() ) {
                lines->add3DLine(grid.getPoint(i, j), grid.getPoint(i + 1, j));
            }
            if ( j + 1 < grid.getVCount() ) {
                lines->add3DLine(grid.getPoint(i, j), grid.getPoint(i, j + 1));
            }
        }
    }
    return lines;
}

Calligraphic3DBuffer* GeometryCalligraphicExporter::exportEdges(QuadMesh& mesh)
{
    /// OWN: returned to the caller.
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();

    addEdges(lines, mesh.getVertexPositions(), mesh.getQuadIndices(),
        mesh.getNumQuads(), 4);
    return lines;
}

Calligraphic3DBuffer* GeometryCalligraphicExporter::exportEdges(TriangleMesh& mesh)
{
    /// OWN: returned to the caller.
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();

    addEdges(lines, mesh.getVertexPositions(), mesh.getTriangleIndexes(),
        mesh.getNumTriangles(), 3);
    return lines;
}

void GeometryCalligraphicExporter::addEdges(Calligraphic3DBuffer* linesRef,
    const java::ArrayList<double>& positions,
    const java::ArrayList<int>& faces, int numFaces, int sides)
{
    // Java null arrays are the empty lists of the C++ port: the loops below
    // do nothing for them
    long numVertices = positions.size() / 3;
    java::HashMap<long, bool> added;
    int f;
    int k;

    for ( f = 0; f < numFaces && sides*f + sides <= faces.size(); f++ ) {
        for ( k = 0; k < sides; k++ ) {
            int a = faces.get(sides*f + k);
            int b = faces.get(sides*f + (k + 1) % sides);
            if ( a == b || a < 0 || b < 0 || a >= numVertices ||
                 b >= numVertices ) {
                continue;
            }
            long key = java::Math::min(a, b) * numVertices + java::Math::max(a, b);
            if ( added.containsKey(key) ) {
                continue;
            }
            added.put(key, true);
            linesRef->add3DLine(positions.get(3*a), positions.get(3*a + 1),
                positions.get(3*a + 2), positions.get(3*b), positions.get(3*b + 1),
                positions.get(3*b + 2));
        }
    }
}
