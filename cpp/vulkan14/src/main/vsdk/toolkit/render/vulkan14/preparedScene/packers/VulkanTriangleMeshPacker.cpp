#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"

/** The data that `TriangleMesh::interpolateTriangleData` reads */
void
VulkanTriangleMeshPacker::addTriangles(const TriangleMesh &source,
    java::ArrayList<double> &positions, java::ArrayList<double> &normals,
    java::ArrayList<double> &textureCoordinates)
{
    // The getters of the arrays are not const, and are only read here
    TriangleMesh &mesh = const_cast<TriangleMesh &>(source);
    const java::ArrayList<double> &vertices = source.getVertexPositionsView();
    const java::ArrayList<int> &indexes = source.getTriangleIndexesView();
    const java::ArrayList<double> &faceNormals = source.getTriangleNormalsView();
    const java::ArrayList<double> &vertexNormals = mesh.getVertexNormals();
    const java::ArrayList<double> &uvs = mesh.getVertexUvs();
    const int vertexCount = source.getNumVertices();
    const int triangleCount = source.getNumTriangles();
    const bool hasUvs = uvs.size() >= 2L * vertexCount;
    // As on the CPU: the normals of the vertices count only with uvs
    const bool isSmooth = hasUvs && vertexNormals.size() >= 3L * vertexCount;

    for (int t = 0; t < triangleCount; t++) {
        Vector3Dd p[3];
        for (int k = 0; k < 3; k++) {
            const long int i = 3L * indexes.get(3L * t + k);
            p[k] = Vector3Dd(vertices.get(i), vertices.get(i + 1), vertices.get(i + 2));
            positions.add(p[k].x());
            positions.add(p[k].y());
            positions.add(p[k].z());
        }
        Vector3Dd face = p[1].subtract(p[0]).crossProduct(p[2].subtract(p[0])).normalized();
        if (faceNormals.size() >= 3L * triangleCount) {
            face = Vector3Dd(faceNormals.get(3L * t), faceNormals.get(3L * t + 1),
                faceNormals.get(3L * t + 2));
        }
        for (int k = 0; k < 3; k++) {
            const long int vertex = indexes.get(3L * t + k);
            normals.add(isSmooth ? vertexNormals.get(3 * vertex) : face.x());
            normals.add(isSmooth ? vertexNormals.get(3 * vertex + 1) : face.y());
            normals.add(isSmooth ? vertexNormals.get(3 * vertex + 2) : face.z());
            textureCoordinates.add(hasUvs ? uvs.get(2 * vertex) : 0.0);
            textureCoordinates.add(hasUvs ? uvs.get(2 * vertex + 1) : 0.0);
        }
    }
}

int
VulkanTriangleMeshPacker::packTriangles(const java::ArrayList<double> &positions,
    const java::ArrayList<double> &normals, const java::ArrayList<double> &textureCoordinates,
    VulkanGeometryTables &tables, bool isTurnedToRay, int type)
{
    const int triangleCount = static_cast<int>(positions.size() / 9);
    const int record = tables.beginGeometry(type);
    tables.addInteger(triangleCount);
    if (triangleCount == 0) {
        return record;
    }
    java::ArrayList<double> boxes(6L * triangleCount);
    for (long int t = 0; t < triangleCount; t++) {
        double minimum[3];
        double maximum[3];
        for (int a = 0; a < 3; a++) {
            const double p0 = positions.get(9 * t + a);
            const double p1 = positions.get(9 * t + 3 + a);
            const double p2 = positions.get(9 * t + 6 + a);
            minimum[a] = java::Math::min(p0, java::Math::min(p1, p2));
            maximum[a] = java::Math::max(p0, java::Math::max(p1, p2));
        }
        TriangleAccelerationStructure::padBox(minimum, maximum);
        for (int a = 0; a < 3; a++) {
            boxes.add(minimum[a]);
        }
        for (int a = 0; a < 3; a++) {
            boxes.add(maximum[a]);
        }
    }
    BinnedSahHierarchy hierarchy;
    hierarchy.build(boxes);
    const java::ArrayList<int> &order = hierarchy.getPrimitiveOrder();
    for (long int i = 0; i < order.size(); i++) {
        tables.addInteger(order.get(i));
    }
    tables.addInteger(isTurnedToRay ? 1 : 0);
    for (long int i = 0; i < order.size(); i++) {
        for (int k = 0; k < 9; k++) {
            tables.addNumber(positions.get(9L * order.get(i) + k));
        }
    }
    for (long int i = 0; i < normals.size(); i++) {
        tables.addNumber(normals.get(i));
    }
    for (long int i = 0; i < textureCoordinates.size(); i++) {
        tables.addNumber(textureCoordinates.get(i));
    }
    tables.setHierarchy(record, tables.addHierarchy(hierarchy, 0));
    return record;
}

bool
VulkanTriangleMeshPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const TriangleMesh *mesh = dynamic_cast<const TriangleMesh *>(&geometry);
    const TriangleMeshGroup *group = dynamic_cast<const TriangleMeshGroup *>(&geometry);
    if (mesh == nullptr && group == nullptr) {
        return false;
    }
    java::ArrayList<double> positions;
    java::ArrayList<double> normals;
    java::ArrayList<double> textureCoordinates;
    if (mesh != nullptr) {
        addTriangles(*mesh, positions, normals, textureCoordinates);
    }
    else {
        const java::ArrayList<TriangleMesh> &meshes =
            const_cast<TriangleMeshGroup *>(group)->getMeshes();
        for (long int i = 0; i < meshes.size(); i++) {
            addTriangles(meshes.get(i), positions, normals, textureCoordinates);
        }
    }
    packTriangles(positions, normals, textureCoordinates, tables);
    return true;
}
