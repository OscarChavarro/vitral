#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygonMeshPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygonTable.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"

namespace {

/** Reads the mesh of a surface, whose getter is protected */
class SurfaceMeshReader : public PolygonalSurface {
  public:
    static const PolygonMesh &read(const PolygonalSurface &surface)
    {
        return (surface.*(&SurfaceMeshReader::getMesh))();
    }
};

}

/** Newell's normal, as `PolygonMesh::computeDerivedData` */
static bool
computeFaceNormal(const PolygonMesh &mesh, const java::ArrayList<int> &face, Vector3Dd &outNormal)
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    // From the first vertex: far from the origin the sums lose digits
    const Vector3Dd origin = mesh.getPosition(face.get(0));
    for (long int i = 0; i < face.size(); i++) {
        const Vector3Dd p = mesh.getPosition(face.get(i)).subtract(origin);
        const Vector3Dd q = mesh.getPosition(face.get((i + 1) % face.size())).subtract(origin);
        x += (p.y() - q.y()) * (p.z() + q.z());
        y += (p.z() - q.z()) * (p.x() + q.x());
        z += (p.x() - q.x()) * (p.y() + q.y());
    }
    const double length = java::Math::sqrt(x * x + y * y + z * z);
    if (!(length > 0.0)) {
        return false;
    }
    outNormal = Vector3Dd(x / length, y / length, z / length);
    return true;
}

/** @return false for a degenerate face, that no ray hits */
static bool
readFaceNormal(const PolygonMesh &mesh, const ElevationGridSurface *grid, int face,
    Vector3Dd &outNormal)
{
    if (!computeFaceNormal(mesh, mesh.getFace(face), outNormal)) {
        return false;
    }
    // The normals per cell of a grid, of two triangles each
    if (grid != nullptr && grid->getNormals().size() > 0 && !grid->isNormalPerVertex()) {
        const Vector3Dd normal = grid->getNormals().get(face / 2);
        const double length = normal.length();
        if (length > 0.0) {
            outNormal = normal.multiply(1.0 / length);
        }
    }
    return true;
}

static void
packAsTriangles(
    const PolygonMesh &mesh, const ElevationGridSurface *grid, VulkanGeometryTables &tables)
{
    java::ArrayList<double> positions;
    java::ArrayList<double> normals;
    java::ArrayList<double> textureCoordinates;
    for (int f = 0; f < mesh.getFaceCount(); f++) {
        Vector3Dd faceNormal;
        if (!readFaceNormal(mesh, grid, f, faceNormal)) {
            continue;
        }
        for (int k = 0; k < 3; k++) {
            const int vertex = mesh.getFace(f).get(k);
            const Vector3Dd p = mesh.getPosition(vertex);
            const Vector3Dd n = mesh.hasNormals() ? mesh.getNormal(vertex) : faceNormal;
            const Vector2Dd uv = mesh.hasUvs() ? mesh.getUv(vertex) : Vector2Dd(0.0, 0.0);
            positions.add(p.x());
            positions.add(p.y());
            positions.add(p.z());
            normals.add(n.x());
            normals.add(n.y());
            normals.add(n.z());
            textureCoordinates.add(uv.x());
            textureCoordinates.add(uv.y());
        }
    }
    VulkanTriangleMeshPacker::packTriangles(
        positions, normals, textureCoordinates, tables, false);
}

static void
packAsPolygons(const PolygonMesh &mesh, VulkanGeometryTables &tables)
{
    VulkanPolygonTable polygons(mesh.hasNormals(), mesh.hasUvs());
    for (int f = 0; f < mesh.getFaceCount(); f++) {
        const java::ArrayList<int> &face = mesh.getFace(f);
        Vector3Dd normal;
        if (!computeFaceNormal(mesh, face, normal)) {
            continue;
        }
        const Vector3Dd point = mesh.getPosition(face.get(0));
        const double tolerance = VSDK::EPSILON *
            (1.0 + java::Math::abs(point.x()) + java::Math::abs(point.y()) +
                java::Math::abs(point.z()));
        polygons.beginFace(normal, point, tolerance);
        polygons.beginLoop(VulkanPolygonTable::PARITY);
        for (long int i = 0; i < face.size(); i++) {
            const int vertex = face.get(i);
            polygons.addVertex(mesh.getPosition(vertex),
                mesh.hasNormals() ? mesh.getNormal(vertex) : Vector3Dd(0.0, 0.0, 0.0),
                mesh.hasUvs() ? mesh.getUv(vertex) : Vector2Dd(0.0, 0.0));
        }
    }
    polygons.write(tables);
}

bool
VulkanPolygonMeshPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const PolygonMesh *mesh = dynamic_cast<const PolygonMesh *>(&geometry);
    const ElevationGridSurface *grid = dynamic_cast<const ElevationGridSurface *>(&geometry);
    const ExtrusionSurface *extrusion = dynamic_cast<const ExtrusionSurface *>(&geometry);
    if (grid != nullptr) {
        mesh = &SurfaceMeshReader::read(*grid);
    }
    else if (extrusion != nullptr) {
        mesh = &SurfaceMeshReader::read(*extrusion);
    }
    if (mesh == nullptr) {
        return false;
    }
    if (!mesh->isValid()) {
        // No ray hits it
        VulkanPolygonTable(false, false).write(tables);
        return true;
    }
    bool isTriangulated = true;
    for (int f = 0; f < mesh->getFaceCount(); f++) {
        isTriangulated = isTriangulated && mesh->getFace(f).size() == 3;
    }
    if (isTriangulated) {
        packAsTriangles(*mesh, grid, tables);
    }
    else {
        packAsPolygons(*mesh, tables);
    }
    return true;
}
