#include "vsdk/toolkit/common/VSDK.h"
#include <stdlib.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitTriangleGroup.h"

ReaderMitTriangleGroup::ReaderMitTriangleGroup() {}
ReaderMitTriangleGroup::~ReaderMitTriangleGroup() {}
void ReaderMitTriangleGroup::reset() { vertices.clear(); triangles.clear(); }
BOOLEAN ReaderMitTriangleGroup::addVertex(const Vector3Dd& vertex) { return vertices.add(vertex); }

BOOLEAN ReaderMitTriangleGroup::addFace(const char* coordinatesRef)
{
    ArrayList<int> indices;
    /// BORROW: `endRef`, parameter `coordinatesRef`; valid in this function; never deleted here.
    const char* cursorRef = coordinatesRef;
    while (*cursorRef != '\0') {
        while (*cursorRef == ' ' || *cursorRef == '\t' || *cursorRef == '\r' || *cursorRef == '\n') ++cursorRef;
        if (*cursorRef == '\0') break;
        /// BORROW: position inside the parsed text; valid during this call.
        char* endRef = NULL;
        const long value = strtol(cursorRef, &endRef, 10);
        if (endRef == cursorRef || value < 0 || value >= vertices.size()) return FALSE;
        if (!indices.add((int)value)) return FALSE;
        cursorRef = endRef;
    }
    if (indices.size() < 3) return FALSE;
    for (long int i = 2; i < indices.size(); ++i) {
        const int a = indices.get(0), b = indices.get(i-1), c = indices.get(i);
        if (a == b || b == c || a == c) continue;
        if (!triangles.add(Triangle(a,b,c))) return FALSE;
    }
    return TRUE;
}

SimpleBody* ReaderMitTriangleGroup::flush(SimpleScene* sceneRef, const SimpleMaterial* materialRef)
{
    if (triangles.isEmpty()) return NULL;
    /// OWN: handed to `geometry`.
    TriangleMesh* mesh = new TriangleMesh();
    mesh->initVertexPositionsArray((int)vertices.size());
    ArrayList<double>& positions = mesh->getVertexPositions();
    for (long int i = 0; i < vertices.size(); ++i) {
        positions.get(i*3) = vertices.get(i).x();
        positions.get(i*3+1) = vertices.get(i).y();
        positions.get(i*3+2) = vertices.get(i).z();
    }
    mesh->setTriangles(triangles);
    // MIT raytracing scenes intersect triangle surfaces from both sides;
    // keep that behavior when the same scene is rasterized.
    mesh->setDoubleSided(TRUE);
    // Prepare shared read-only normals before parallel ray tracing starts.
    mesh->calculateNormals();
    /// OWN: handed to list `simpleBodies`, returned to the caller.
    SimpleBody* body = new SimpleBody();
    body->setGeometry(mesh);
    body->setMaterial(new SimpleMaterial(*materialRef));
    sceneRef->addBody(body);
    triangles.clear();
    return body;
}
