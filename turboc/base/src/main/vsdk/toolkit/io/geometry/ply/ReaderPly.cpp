#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileInputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/FutureTask.h"
#include "java/util/concurrent/Future.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyRecords.h"

struct ReaderPlyTriangleIndices {
    int point0;
    int point1;
    int point2;

    // Only used by ArrayList
    ReaderPlyTriangleIndices() : point0(0), point1(0), point2(0)
    {
    }

    ReaderPlyTriangleIndices(int inA, int inB, int inC) : point0(inA), point1(inB), point2(inC)
    {
    }
};

// The fan of triangles of a polygon: (0, i - 1, i) for each i.
static void addFaceTriangles(
    const ArrayList<int>& indices,
    ArrayList<ReaderPlyTriangleIndices>* triangles)
{
    if ( triangles == 0 || indices.size() < 3 ) {
        return;
    }

    for ( long int i = 2; i < indices.size(); i++ ) {
        triangles->add(ReaderPlyTriangleIndices(indices.get(0), indices.get(i - 1), indices.get(i)));
    }
}

// The x, y and z of a vertex record; 0 for those it has not.
static Vector3Dd readVertex(const _ReaderPlyElement& element, _ReaderPlyRecords& records)
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    long int i;

    for ( i = 0; i < element.getProperties().size(); i++ ) {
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

// Adds the triangles of the vertex index lists of a face record.
static void readFace(
    const _ReaderPlyElement& element,
    _ReaderPlyRecords& records,
    ArrayList<ReaderPlyTriangleIndices>* triangles)
{
    long int i;
    int j;

    for ( i = 0; i < element.getProperties().size(); i++ ) {
        const _ReaderPlyProperty& property = element.getProperties().get(i);
        if ( !records.hasMore() ) {
            break;
        }
        if ( property.isFaceIndexList() ) {
            int count = records.readInt(property.getCountType());
            ArrayList<int> indices;
            for ( j = 0; j < count && records.hasMore(); j++ ) {
                indices.add(records.readInt(property.getType()));
            }
            addFaceTriangles(indices, triangles);
        }
        else if ( property.isList() ) {
            records.skipList(property);
        }
        else {
            records.skip(property.getType());
        }
    }
}

static SimpleMaterial* makeDefaultPlyMaterial()
{
    SimpleMaterial* material = new SimpleMaterial();
    *material = material->withAmbient(ColorRgb(0.18, 0.18, 0.18));
    *material = material->withDiffuse(ColorRgb(0.72, 0.76, 0.70));
    *material = material->withSpecular(ColorRgb(0.2, 0.2, 0.2));
    *material = material->withDoubleSided(FALSE);
    return material;
}

class ReaderPlyVertexBuildTask : public Callable< ArrayList<Vertex>* > {
private:
    const ArrayList<Vector3Dd>* vertices;

public:
    explicit ReaderPlyVertexBuildTask(const ArrayList<Vector3Dd>* inVertices)
        : vertices(inVertices)
    {
    }

    virtual ArrayList<Vertex>* call()
    {
        ArrayList<Vertex>* out = new ArrayList<Vertex>();
        if ( vertices == 0 ) {
            return out;
        }
        out->ensureCapacity(vertices->size());
        for ( long int i = 0; i < vertices->size(); i++ ) {
            Vertex vertex((*vertices).get(i));
            out->add(vertex);
        }
        return out;
    }
};

class ReaderPlyTriangleBuildTask : public Callable< ArrayList<Triangle>* > {
private:
    const ArrayList<ReaderPlyTriangleIndices>* triangles;
    int vertexCount;

public:
    ReaderPlyTriangleBuildTask(
        const ArrayList<ReaderPlyTriangleIndices>* inTriangles,
        int inVertexCount)
        : triangles(inTriangles), vertexCount(inVertexCount)
    {
    }

    virtual ArrayList<Triangle>* call()
    {
        ArrayList<Triangle>* out = new ArrayList<Triangle>();
        if ( triangles == 0 ) {
            return out;
        }
        out->ensureCapacity(triangles->size());
        for ( long int i = 0; i < triangles->size(); i++ ) {
            const ReaderPlyTriangleIndices& t = (*triangles).get(i);
            if ( t.point0 >= 0 && t.point0 < vertexCount &&
                 t.point1 >= 0 && t.point1 < vertexCount &&
                 t.point2 >= 0 && t.point2 < vertexCount ) {
                out->add(Triangle(t.point0, t.point1, t.point2));
            }
        }
        return out;
    }
};

static TriangleMesh* buildTriangleMesh(
    const ArrayList<Vector3Dd>& vertices,
    const ArrayList<ReaderPlyTriangleIndices>& triangles)
{
    if ( vertices.size() <= 0 || triangles.size() <= 0 ) {
        return 0;
    }

    // DOS/Turbo C++ has no pthread implementation.  These two independent
    // tasks are an optimization only, so run them synchronously there and do
    // not instantiate Future (whose exception path needs thread support).
#ifdef VITRAL_WITHOUT_PTHREADS
    ReaderPlyVertexBuildTask vertexTask(&vertices);
    ReaderPlyTriangleBuildTask triangleTask(&triangles, (int)vertices.size());
    ArrayList<Vertex>* meshVertices = vertexTask.call();
    ArrayList<Triangle>* meshTriangles = triangleTask.call();
#else
    ExecutorService* executorService = Executors::newFixedThreadPool(2);
    Future< ArrayList<Vertex>* > vertexFuture =
        FutureTask< ArrayList<Vertex>* >::submit(executorService,
            new ReaderPlyVertexBuildTask(&vertices));
    Future< ArrayList<Triangle>* > triangleFuture =
        FutureTask< ArrayList<Triangle>* >::submit(executorService,
            new ReaderPlyTriangleBuildTask(&triangles, (int)vertices.size()));

    ArrayList<Vertex>* meshVertices = vertexFuture.get();
    ArrayList<Triangle>* meshTriangles = triangleFuture.get();
    executorService->shutdownNow();
    delete executorService;
#endif

    if ( meshTriangles->size() == 0 ) {
        delete meshVertices;
        delete meshTriangles;
        return 0;
    }

    TriangleMesh* mesh = new TriangleMesh();
    mesh->setName("PLY mesh");
    mesh->setVertexes(*meshVertices, FALSE, FALSE, FALSE, FALSE);
    mesh->setTriangles(*meshTriangles);
    mesh->calculateNormals();

    ArrayList<SimpleMaterial*> materials;
    materials.add(makeDefaultPlyMaterial());
    mesh->setMaterials(materials);
    mesh->setOwnsMaterials(TRUE);
    ArrayList< ArrayList<int> > materialRanges;
    ArrayList<int> materialRange;
    materialRange.add(0);
    materialRange.add(0);
    materialRanges.add(materialRange);
    mesh->setMaterialRanges(materialRanges);

    delete meshVertices;
    delete meshTriangles;
    return mesh;
}

static void rotateLikeObj(ArrayList<Vector3Dd>& vertices)
{
    const double pi = 3.14159265358979323846;
    Matrix4x4d rotation;
    rotation = rotation.axisRotation(90.0 * pi / 180.0, Vector3Dd(1, 0, 0));

    for ( long int i = 0; i < vertices.size(); i++ ) {
        vertices.get(i) = rotation.multiply(vertices.get(i));
    }
}

ReaderPlyResult* ReaderPly::importGeometry(const File& sceneFile, String* problem)
{
    FileInputStream inputStream(sceneFile.getPath().c_str());
    ReaderPlyResult* result = importGeometry(inputStream, problem);
    inputStream.close();
    return result;
}

ReaderPlyResult* ReaderPly::importGeometry(InputStream& inputStream, String* problem)
{
    _ReaderPlyHeader header;
    if ( !_ReaderPlyHeader::read(inputStream, &header, problem) ) {
        return 0;
    }
    _ReaderPlyRecords* records = _ReaderPlyRecords::of(header, inputStream);
    ArrayList<Vector3Dd> vertices;
    ArrayList<ReaderPlyTriangleIndices> triangles;
    long int i;
    int j;

    for ( i = 0; i < header.getElements().size() && !records->failed(); i++ ) {
        const _ReaderPlyElement& element = header.getElements().get(i);
        if ( element.getName().equals("vertex") ) {
            vertices.ensureCapacity(element.getCount());
        }
        for ( j = 0; j < element.getCount() && !records->failed(); j++ ) {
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
    if ( records->failed() ) {
        if ( problem != 0 ) {
            *problem = records->getProblem();
        }
        delete records;
        return 0;
    }
    delete records;

    rotateLikeObj(vertices);

    ReaderPlyResult* result = new ReaderPlyResult();
    result->setPointCloud(vertices);
    result->setTriangleMesh(buildTriangleMesh(vertices, triangles));
    return result;
}

static void addMeshToScene(TriangleMesh* mesh, ArrayList<SimpleBody*>& bodies)
{
    if ( mesh == 0 ) {
        return;
    }
    SimpleBody* body = new SimpleBody();
    body->setGeometry(mesh);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(makeDefaultPlyMaterial());
    bodies.add(body);
}

void ReaderPly::importEnvironment(const File& sceneFile, SimpleScene* scene)
{
    String problem;
    if ( scene == 0 ) {
        return;
    }

    ReaderPlyResult* result = importGeometry(sceneFile, &problem);
    if ( result == 0 ) {
        Logger::reportMessage("ReaderPly", Logger::ERROR, "importEnvironment", problem.c_str());
        return;
    }
    TriangleMesh* mesh = result->detachTriangleMesh();
    delete result;
    if ( mesh == 0 ) {
        Logger::reportMessage("ReaderPly", Logger::WARNING, "importEnvironment",
                              "PLY file contains no triangle mesh");
        return;
    }
    addMeshToScene(mesh, scene->getSimpleBodies());
}
