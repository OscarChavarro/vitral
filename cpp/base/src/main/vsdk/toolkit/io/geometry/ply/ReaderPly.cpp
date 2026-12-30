#include "java/io/FileInputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/Future.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyRecords.h"

class ReaderPlyTriangleIndices {
private:
    int point0;
    int point1;
    int point2;

public:
    // Only used by ArrayList
    ReaderPlyTriangleIndices() : point0(0), point1(0), point2(0)
    {
    }

    ReaderPlyTriangleIndices(int inA, int inB, int inC) : point0(inA), point1(inB), point2(inC)
    {
    }

    int getPoint0() const { return point0; }
    int getPoint1() const { return point1; }
    int getPoint2() const { return point2; }
};

/** The fan of triangles of a polygon: (0, i - 1, i) for each i. */
/// BORROW: `trianglesRef`: valid during the call; never deleted here.
static void addFaceTriangles(
    const java::ArrayList<int>& indices,
    java::ArrayList<ReaderPlyTriangleIndices>* trianglesRef)
{
    if ( trianglesRef == 0 || indices.size() < 3 ) {
        return;
    }

    for ( long int i = 2; i < indices.size(); i++ ) {
        trianglesRef->add(ReaderPlyTriangleIndices(indices.get(0), indices.get(i - 1), indices.get(i)));
    }
}

/** The x, y and z of a vertex record; 0 for those it has not. */
static Vector3Dd readVertex(const _ReaderPlyElement& element, _ReaderPlyRecords& records)
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    for ( long int i = 0; i < element.getProperties().size(); i++ ) {
        const _ReaderPlyProperty& property = element.getProperties().get(i);
        if ( !records.hasMore() ) {
            break;
        }
        if ( property.isList() ) {
            records.skipList(property);
            continue;
        }
        double value = records.readDouble(property.getType());
        if ( property.getName().equals("x") ) {
            x = value;
        }
        else if ( property.getName().equals("y") ) {
            y = value;
        }
        else if ( property.getName().equals("z") ) {
            z = value;
        }
    }
    return Vector3Dd(x, y, z);
}

/** Adds the triangles of the vertex index lists of a face record. */
/// BORROW: `trianglesRef`: valid during the call; never deleted here.
static void readFace(
    const _ReaderPlyElement& element,
    _ReaderPlyRecords& records,
    java::ArrayList<ReaderPlyTriangleIndices>* trianglesRef)
{
    for ( long int i = 0; i < element.getProperties().size(); i++ ) {
        const _ReaderPlyProperty& property = element.getProperties().get(i);
        if ( !records.hasMore() ) {
            break;
        }
        if ( property.isFaceIndexList() ) {
            int count = records.readInt(property.getCountType());
            java::ArrayList<int> indices;
            for ( int j = 0; j < count && records.hasMore(); j++ ) {
                indices.add(records.readInt(property.getType()));
            }
            addFaceTriangles(indices, trianglesRef);
        }
        else if ( property.isList() ) {
            records.skipList(property);
        }
        else {
            records.skip(property.getType());
        }
    }
}

/// OWN (return): new object; the caller deletes it.
static SimpleMaterial* makeDefaultPlyMaterial()
{
    /// OWN: returned to the caller.
    SimpleMaterial* material = new SimpleMaterial();
    *material = material->withAmbient(ColorRgb(0.18, 0.18, 0.18));
    *material = material->withDiffuse(ColorRgb(0.72, 0.76, 0.70));
    *material = material->withSpecular(ColorRgb(0.2, 0.2, 0.2));
    *material = material->withDoubleSided(false);
    return material;
}

class ReaderPlyVertexBuildTask : public java::Callable< java::ArrayList<Vertex>* > {
private:
    /// BORROW: vertices of `buildTriangleMesh`, which waits for this task; never deleted here.
    const java::ArrayList<Vector3Dd>* verticesRef;

public:
    /// BORROW: `inVerticesRef`: list of `buildTriangleMesh`; must outlive the task; never deleted
    /// here.
    explicit ReaderPlyVertexBuildTask(const java::ArrayList<Vector3Dd>* inVerticesRef)
        : verticesRef(inVerticesRef)
    {
    }

    /// OWN (return): null, or a new object; the caller of `Future::get` deletes it.
    virtual java::ArrayList<Vertex>* call()
    {
        /// OWN: returned to the caller.
        java::ArrayList<Vertex>* out = new java::ArrayList<Vertex>();
        if ( verticesRef == 0 ) {
            return out;
        }
        out->ensureCapacity(verticesRef->size());
        for ( long int i = 0; i < verticesRef->size(); i++ ) {
            Vertex vertex((*verticesRef).get(i));
            out->add(vertex);
        }
        return out;
    }
};

class ReaderPlyTriangleBuildTask : public java::Callable< java::ArrayList<Triangle>* > {
private:
    /// BORROW: triangles of `buildTriangleMesh`, which waits for this task; never deleted here.
    const java::ArrayList<ReaderPlyTriangleIndices>* trianglesRef;
    int vertexCount;

public:
    /// BORROW: `inTrianglesRef`: list of `buildTriangleMesh`; must outlive the task; never deleted
    /// here.
    ReaderPlyTriangleBuildTask(
        const java::ArrayList<ReaderPlyTriangleIndices>* inTrianglesRef,
        int inVertexCount)
        : trianglesRef(inTrianglesRef), vertexCount(inVertexCount)
    {
    }

    /// OWN (return): null, or a new object; the caller of `Future::get` deletes it.
    virtual java::ArrayList<Triangle>* call()
    {
        /// OWN: returned to the caller.
        java::ArrayList<Triangle>* out = new java::ArrayList<Triangle>();
        if ( trianglesRef == 0 ) {
            return out;
        }
        out->ensureCapacity(trianglesRef->size());
        for ( long int i = 0; i < trianglesRef->size(); i++ ) {
            const ReaderPlyTriangleIndices& t = (*trianglesRef).get(i);
            if ( t.getPoint0() >= 0 && t.getPoint0() < vertexCount &&
                 t.getPoint1() >= 0 && t.getPoint1() < vertexCount &&
                 t.getPoint2() >= 0 && t.getPoint2() < vertexCount ) {
                out->add(Triangle(t.getPoint0(), t.getPoint1(), t.getPoint2()));
            }
        }
        return out;
    }
};

/// OWN (return): new mesh, or null without triangles; the caller deletes it.
static TriangleMesh* buildTriangleMesh(
    const java::ArrayList<Vector3Dd>& vertices,
    const java::ArrayList<ReaderPlyTriangleIndices>& triangles)
{
    if ( vertices.size() <= 0 || triangles.size() <= 0 ) {
        return 0;
    }

    /// OWN: deleted in this function.
    java::ExecutorService* executorService = java::Executors::newFixedThreadPool(2);
    java::Future< java::ArrayList<Vertex>* > vertexFuture =
        executorService->submit(new ReaderPlyVertexBuildTask(&vertices));
    java::Future< java::ArrayList<Triangle>* > triangleFuture =
        executorService->submit(new ReaderPlyTriangleBuildTask(&triangles, (int)vertices.size()));

    /// OWN: list created by the vertex task; deleted in this function.
    java::ArrayList<Vertex>* meshVertices = vertexFuture.get();
    /// OWN: list created by the triangle task; deleted in this function.
    java::ArrayList<Triangle>* meshTriangles = triangleFuture.get();
    executorService->shutdownNow();
    delete executorService;

    if ( meshTriangles->size() == 0 ) {
        delete meshVertices;
        delete meshTriangles;
        return 0;
    }

    /// OWN: returned to the caller.
    TriangleMesh* mesh = new TriangleMesh();
    mesh->setName("PLY mesh");
    mesh->setVertexes(*meshVertices, false, false, false, false);
    mesh->setTriangles(*meshTriangles);
    mesh->calculateNormals();

    java::ArrayList<SimpleMaterial*> materials;
    materials.add(makeDefaultPlyMaterial());
    mesh->setMaterials(materials);
    mesh->setOwnsMaterials(true);
    java::ArrayList< java::ArrayList<int> > materialRanges;
    java::ArrayList<int> materialRange;
    materialRange.add(0);
    materialRange.add(0);
    materialRanges.add(materialRange);
    mesh->setMaterialRanges(materialRanges);

    delete meshVertices;
    delete meshTriangles;
    return mesh;
}

static void rotateLikeObj(java::ArrayList<Vector3Dd>& vertices)
{
    const double pi = 3.14159265358979323846;
    Matrix4x4d rotation;
    rotation = rotation.axisRotation(90.0 * pi / 180.0, Vector3Dd(1, 0, 0));

    for ( long int i = 0; i < vertices.size(); i++ ) {
        vertices.get(i) = rotation.multiply(vertices.get(i));
    }
}

ReaderPlyResult* ReaderPly::importGeometry(const java::File& sceneFile)
{
    java::FileInputStream inputStream(sceneFile.getPath().c_str());
    /// OWN: returned to the caller.
    ReaderPlyResult* result = importGeometry(inputStream);
    inputStream.close();
    return result;
}

ReaderPlyResult* ReaderPly::importGeometry(java::InputStream& inputStream)
{
    _ReaderPlyHeader header = _ReaderPlyHeader::read(inputStream);
    /// OWN: deleted in this function.
    _ReaderPlyRecords* records = _ReaderPlyRecords::of(header, inputStream);
    java::ArrayList<Vector3Dd> vertices;
    java::ArrayList<ReaderPlyTriangleIndices> triangles;

    try {
        for ( long int i = 0; i < header.getElements().size(); i++ ) {
            const _ReaderPlyElement& element = header.getElements().get(i);
            if ( element.getName().equals("vertex") ) {
                vertices.ensureCapacity(element.getCount());
            }
            for ( int j = 0; j < element.getCount(); j++ ) {
                records->begin();
                if ( element.getName().equals("vertex") ) {
                    vertices.add(readVertex(element, *records));
                }
                else if ( element.getName().equals("face") ) {
                    readFace(element, *records, &triangles);
                }
                else {
                    records->skipRest(element);
                }
            }
        }
    }
    catch ( ... ) {
        delete records;
        throw;
    }
    delete records;

    rotateLikeObj(vertices);

    /// OWN: returned to the caller.
    ReaderPlyResult* result = new ReaderPlyResult();
    result->setPointCloud(vertices);
    result->setTriangleMesh(buildTriangleMesh(vertices, triangles));
    return result;
}

/// OWN: `mesh`: ownership passes to the new body of the scene; may be null.
static void addMeshToScene(TriangleMesh* mesh, java::ArrayList<SimpleBody*>& bodies)
{
    if ( mesh == 0 ) {
        return;
    }
    /// OWN: handed to list `bodies`.
    SimpleBody* body = new SimpleBody();
    body->setGeometry(mesh);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(makeDefaultPlyMaterial());
    bodies.add(body);
}

void ReaderPly::importEnvironment(const java::File& sceneFile, SimpleScene* sceneRef)
{
    if ( sceneRef == 0 ) {
        return;
    }

    /// OWN: deleted in this function.
    ReaderPlyResult* result = importGeometry(sceneFile);
    /// BORROW: result of `ReaderPlyResult::detachTriangleMesh`; valid in this function; never
    /// deleted here.
    TriangleMesh* meshRef = result->detachTriangleMesh();
    delete result;
    if ( meshRef == 0 ) {
        Logger::reportMessage("ReaderPly", Logger::WARNING, "importEnvironment",
                              "PLY file contains no triangle mesh");
        return;
    }
    addMeshToScene(meshRef, sceneRef->getSimpleBodies());
}
