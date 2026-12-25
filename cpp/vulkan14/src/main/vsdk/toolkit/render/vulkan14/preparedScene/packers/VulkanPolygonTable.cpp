#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygonTable.h"

VulkanPolygonTable::VulkanPolygonTable(bool inHasNormals, bool inHasCoordinates)
    : hasNormals(inHasNormals), hasCoordinates(inHasCoordinates)
{
}

void
VulkanPolygonTable::beginFace(const Vector3Dd &normal, const Vector3Dd &point, double tolerance)
{
    const double x = java::Math::abs(normal.x());
    const double y = java::Math::abs(normal.y());
    const double z = java::Math::abs(normal.z());
    faces.add(static_cast<int>(loops.size()));
    faces.add(0);
    faces.add(x >= y && x >= z ? 0 : y >= z ? 1 : 2);
    faceNumbers.add(normal.x());
    faceNumbers.add(normal.y());
    faceNumbers.add(normal.z());
    faceNumbers.add(point.x());
    faceNumbers.add(point.y());
    faceNumbers.add(point.z());
    faceNumbers.add(tolerance);
    facePoint = point;
    for (int a = 0; a < 6; a++) {
        boxes.add(a < 3 ? java::Double::MAX_VALUE : -java::Double::MAX_VALUE);
    }
}

void
VulkanPolygonTable::beginLoop(int rule)
{
    faces.get(faces.size() - 2)++;
    loops.add(rule);
    loops.add(static_cast<int>(vertices.size()));
    loops.add(0);
}

void
VulkanPolygonTable::addVertex(const Vector3Dd &position)
{
    addVertex(position, Vector3Dd(0.0, 0.0, 0.0), Vector2Dd(0.0, 0.0));
}

void
VulkanPolygonTable::addVertex(
    const Vector3Dd &position, const Vector3Dd &normal, const Vector2Dd &coordinates)
{
    loops.get(loops.size() - 1)++;
    const double values[VERTEX_SIZE] = {position.x() - facePoint.x(),
        position.y() - facePoint.y(), position.z() - facePoint.z(), normal.x(), normal.y(),
        normal.z(), coordinates.x(), coordinates.y()};
    for (int i = 0; i < VERTEX_SIZE; i++) {
        vertices.add(values[i]);
    }
    const double p[3] = {position.x(), position.y(), position.z()};
    double *box = &boxes.get(boxes.size() - 6);
    for (int a = 0; a < 3; a++) {
        box[a] = java::Math::min(box[a], p[a]);
        box[a + 3] = java::Math::max(box[a + 3], p[a]);
    }
}

void
VulkanPolygonTable::write(VulkanGeometryTables &tables) const
{
    const int count = static_cast<int>(faces.size() / FACE_INTEGERS);
    const int record = tables.beginGeometry(VulkanGeometryType::POLYGON_MESH);
    const int header = tables.addInteger(count);
    tables.addInteger((hasNormals ? 1 : 0) | (hasCoordinates ? 2 : 0));
    if (count == 0) {
        return;
    }

    java::ArrayList<double> padded = boxes;
    for (long int f = 0; f < count; f++) {
        double *box = &padded.get(6 * f);
        TriangleAccelerationStructure::padBox(box, box + 3);
        // Points of the border tolerance are hits too
        for (int a = 0; a < 3; a++) {
            box[a] -= faceNumbers.get(FACE_NUMBERS * f + 6);
            box[a + 3] += faceNumbers.get(FACE_NUMBERS * f + 6);
        }
    }
    BinnedSahHierarchy hierarchy;
    hierarchy.build(padded, 2);
    const java::ArrayList<int> &order = hierarchy.getPrimitiveOrder();
    for (long int i = 0; i < order.size(); i++) {
        tables.addInteger(order.get(i));
    }
    const int firstLoop =
        static_cast<int>(tables.getIntegers().size()) - header + FACE_INTEGERS * count;
    for (long int i = 0; i < faces.size(); i++) {
        tables.addInteger(faces.get(i) + (i % FACE_INTEGERS == 0 ? firstLoop : 0));
    }
    for (long int i = 0; i < loops.size(); i++) {
        tables.addInteger(loops.get(i) + (i % LOOP_SIZE == 1 ? FACE_NUMBERS * count : 0));
    }
    for (long int i = 0; i < faceNumbers.size(); i++) {
        tables.addNumber(faceNumbers.get(i));
    }
    for (long int i = 0; i < vertices.size(); i++) {
        tables.addNumber(vertices.get(i));
    }
    tables.setHierarchy(record, tables.addHierarchy(hierarchy, 0));
}
