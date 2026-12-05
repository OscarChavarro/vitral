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
#include "vsdk/toolkit/io/geometry/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/_ReaderPlyHeader.h"
#include "vsdk/toolkit/io/geometry/_ReaderPlyRecords.h"

struct ReaderPlyTriangleIndices {
    int point0;
    int point1;
    int point2;

    ReaderPlyTriangleIndices() : point0(0), point1(0), point2(0)
    {
    }

    ReaderPlyTriangleIndices(int inA, int inB, int inC) : point0(inA), point1(inB), point2(inC)
    {
    }
};

<<<<<<< Updated upstream
// The fan of triangles of a polygon: (0, i - 1, i) for each i.
=======
static ArrayList<String> splitWhitespace(const String& line)
{
    ArrayList<String> tokens;
    int i = 0;
    const int n = line.length();

    while ( i < n ) {
        while ( i < n && isspace((unsigned char)line.charAt(i)) ) {
            i++;
        }
        if ( i >= n ) {
            break;
        }
        int start = i;
        while ( i < n && !isspace((unsigned char)line.charAt(i)) ) {
            i++;
        }
        tokens.add(line.substring(start, i));
    }
    return tokens;
}

static BOOLEAN readPlyAsciiLine(InputStream& inputStream, String* outLine)
{
    if ( outLine == 0 ) {
        return FALSE;
    }

    char* rawLine = PersistenceElement::readAsciiLine(inputStream);
    if ( rawLine == 0 ) {
        return FALSE;
    }
    *outLine = String(rawLine);
    free(rawLine);
    return TRUE;
}

static BOOLEAN readHeader(InputStream& inputStream, ReaderPlyHeader* header)
{
    if ( header == 0 ) {
        return FALSE;
    }

    String line;
    if ( !readPlyAsciiLine(inputStream, &line) ) {
        return FALSE;
    }
    ArrayList<String> tokens = splitWhitespace(line);
    if ( tokens.size() < 1 || !tokens.get(0).equals("ply") ) {
        Logger::reportMessage("ReaderPly", Logger::ERROR, "readHeader", "input is not a PLY stream");
        return FALSE;
    }

    int currentElement = -1;
    while ( readPlyAsciiLine(inputStream, &line) ) {
        tokens = splitWhitespace(line);
        if ( tokens.size() == 0 ) {
            continue;
        }

        if ( tokens.get(0).equals("end_header") ) {
            return TRUE;
        }
        if ( tokens.get(0).equals("comment") || tokens.get(0).equals("obj_info") ) {
            continue;
        }
        if ( tokens.get(0).equals("format") && tokens.size() >= 2 ) {
            if ( tokens.get(1).equals("ascii") ) {
                header->format = READER_PLY_ASCII;
            }
            else if ( tokens.get(1).equals("binary_little_endian") ) {
                header->format = READER_PLY_BINARY_LITTLE_ENDIAN;
            }
            else if ( tokens.get(1).equals("binary_big_endian") ) {
                header->format = READER_PLY_BINARY_BIG_ENDIAN;
            }
            else {
                Logger::reportMessage("ReaderPly", Logger::ERROR, "readHeader", "unsupported PLY format");
                return FALSE;
            }
            continue;
        }
        if ( tokens.get(0).equals("element") && tokens.size() >= 3 ) {
            ReaderPlyElement element;
            element.name = tokens.get(1);
            element.count = atoi(tokens.get(2).c_str());
            header->elements.add(element);
            currentElement = (int)header->elements.size() - 1;
            continue;
        }
        if ( tokens.get(0).equals("property") && currentElement >= 0 ) {
            ReaderPlyProperty property;
            if ( tokens.size() >= 5 && tokens.get(1).equals("list") ) {
                property.isList = TRUE;
                property.countType = tokens.get(2);
                property.valueType = tokens.get(3);
                property.name = tokens.get(4);
            }
            else if ( tokens.size() >= 3 ) {
                property.isList = FALSE;
                property.type = tokens.get(1);
                property.name = tokens.get(2);
            }
            header->elements.get(currentElement).properties.add(property);
        }
    }

    Logger::reportMessage("ReaderPly", Logger::ERROR, "readHeader", "missing end_header");
    return FALSE;
}

static int plyTypeSize(const String& type)
{
    if ( type.equals("char") || type.equals("int8") || type.equals("uchar") || type.equals("uint8") ) {
        return 1;
    }
    if ( type.equals("short") || type.equals("int16") || type.equals("ushort") || type.equals("uint16") ) {
        return 2;
    }
    if ( type.equals("int") || type.equals("int32") || type.equals("uint") || type.equals("uint32") ||
         type.equals("float") || type.equals("float32") ) {
        return 4;
    }
    if ( type.equals("double") || type.equals("float64") ) {
        return 8;
    }
    return 0;
}

static unsigned long long readUnsignedIntegerBytes(
    InputStream& inputStream, int bytes, BOOLEAN bigEndian)
{
    unsigned char buffer[8];
    for ( int i = 0; i < 8; i++ ) {
        buffer[i] = 0;
    }

    PersistenceElement::readBytes(inputStream, buffer, bytes);

    unsigned long long value = 0;
    if ( bigEndian ) {
        for ( int i = 0; i < bytes; i++ ) {
            value = (value << 8) | ((unsigned long long)buffer[i]);
        }
    }
    else {
        for ( int i = bytes - 1; i >= 0; i-- ) {
            value = (value << 8) | ((unsigned long long)buffer[i]);
        }
    }
    return value;
}

static long long unsignedToSigned(unsigned long long value, int bytes)
{
    if ( bytes == 1 && value >= VSDK_ULL(128) ) {
        return (long long)value - VSDK_LL(256);
    }
    if ( bytes == 2 && value >= VSDK_ULL(32768) ) {
        return (long long)value - VSDK_LL(65536);
    }
    if ( bytes == 4 && value >= VSDK_ULL(2147483648) ) {
        return (long long)value - VSDK_LL(4294967296);
    }
    return (long long)value;
}

static BOOLEAN isSignedIntegerType(const String& type)
{
    return type.equals("char") || type.equals("int8") ||
           type.equals("short") || type.equals("int16") ||
           type.equals("int") || type.equals("int32");
}

static BOOLEAN isFloatType(const String& type)
{
    return type.equals("float") || type.equals("float32") || type.equals("double") || type.equals("float64");
}

static double readBinaryScalarAsDouble(
    InputStream& inputStream, const String& type, BOOLEAN bigEndian)
{
    const int bytes = plyTypeSize(type);
    if ( bytes <= 0 ) {
        return 0.0;
    }

    unsigned long long raw = readUnsignedIntegerBytes(inputStream, bytes, bigEndian);
    if ( isFloatType(type) ) {
        if ( bytes == 4 ) {
            unsigned int v = (unsigned int)raw;
            float out = 0.0F;
            memcpy(&out, &v, sizeof(float));
            return (double)out;
        }
        unsigned long long v = raw;
        double out = 0.0;
        memcpy(&out, &v, sizeof(double));
        return out;
    }

    if ( isSignedIntegerType(type) ) {
        return (double)unsignedToSigned(raw, bytes);
    }
    return (double)raw;
}

static int readBinaryScalarAsInt(
    InputStream& inputStream, const String& type, BOOLEAN bigEndian)
{
    return (int)readBinaryScalarAsDouble(inputStream, type, bigEndian);
}

static void skipBinaryScalar(InputStream& inputStream, const String& type)
{
    const int bytes = plyTypeSize(type);
    unsigned char buffer[8];
    if ( bytes > 0 ) {
        PersistenceElement::readBytes(inputStream, buffer, bytes);
    }
}

>>>>>>> Stashed changes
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

<<<<<<< Updated upstream
    for ( i = 0; i < element.properties.size(); i++ ) {
        const _ReaderPlyProperty& property = element.properties.get(i);
        if ( !records.hasMore() ) {
            break;
        }
        if ( property.list ) {
            records.skipList(property);
            continue;
        }
        double value = records.readDouble(property.type);
=======
    for ( long int i = 0; i < element.properties.size() && tokenIndex < tokens.size(); i++ ) {
        const ReaderPlyProperty& property = element.properties.get(i);
        if ( property.isList ) {
            int count = atoi(tokens.get(tokenIndex).c_str());
            tokenIndex++;
            tokenIndex += count;
            continue;
        }

        double value = atof(tokens.get(tokenIndex).c_str());
        tokenIndex++;
>>>>>>> Stashed changes
        if ( property.name.equals("x") ) {
            x = value;
        }
        else if ( property.name.equals("y") ) {
            y = value;
        }
        else if ( property.name.equals("z") ) {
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
<<<<<<< Updated upstream
    long int i;
    int j;

    for ( i = 0; i < element.properties.size(); i++ ) {
        const _ReaderPlyProperty& property = element.properties.get(i);
        if ( !records.hasMore() ) {
            break;
        }
        if ( property.isFaceIndexList() ) {
            int count = records.readInt(property.countType);
            ArrayList<int> indices;
            for ( j = 0; j < count && records.hasMore(); j++ ) {
                indices.add(records.readInt(property.type));
=======
    ArrayList<String> tokens = splitWhitespace(line);
    int tokenIndex = 0;

    for ( long int i = 0; i < element.properties.size() && tokenIndex < tokens.size(); i++ ) {
        const ReaderPlyProperty& property = element.properties.get(i);
        if ( property.isList ) {
            int count = atoi(tokens.get(tokenIndex).c_str());
            tokenIndex++;
            ArrayList<int> indices;
            for ( int j = 0; j < count && tokenIndex < tokens.size(); j++ ) {
                int index = atoi(tokens.get(tokenIndex).c_str());
                tokenIndex++;
                if ( property.name.equals("vertex_indices") || property.name.equals("vertex_index") ) {
                    indices.add(index);
                }
            }
            if ( property.name.equals("vertex_indices") || property.name.equals("vertex_index") ) {
                addFaceTriangles(indices, triangles);
            }
        }
        else {
            tokenIndex++;
        }
    }
}

static void skipAsciiElementRecord(const ReaderPlyElement&, const String&)
{
}

static void readVertexBinary(
    InputStream& inputStream,
    const ReaderPlyElement& element,
    BOOLEAN bigEndian,
    ArrayList<Vector3Dd>* vertices)
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    for ( long int i = 0; i < element.properties.size(); i++ ) {
        const ReaderPlyProperty& property = element.properties.get(i);
        if ( property.isList ) {
            int count = readBinaryScalarAsInt(inputStream, property.countType, bigEndian);
            for ( int j = 0; j < count; j++ ) {
                skipBinaryScalar(inputStream, property.valueType);
            }
            continue;
        }

        double value = readBinaryScalarAsDouble(inputStream, property.type, bigEndian);
        if ( property.name.equals("x") ) {
            x = value;
        }
        else if ( property.name.equals("y") ) {
            y = value;
        }
        else if ( property.name.equals("z") ) {
            z = value;
        }
    }

    vertices->add(Vector3Dd(x, y, z));
}

static void readFaceBinary(
    InputStream& inputStream,
    const ReaderPlyElement& element,
    BOOLEAN bigEndian,
    ArrayList<ReaderPlyTriangleIndices>* triangles)
{
    for ( long int i = 0; i < element.properties.size(); i++ ) {
        const ReaderPlyProperty& property = element.properties.get(i);
        if ( property.isList ) {
            int count = readBinaryScalarAsInt(inputStream, property.countType, bigEndian);
            ArrayList<int> indices;
            for ( int j = 0; j < count; j++ ) {
                int index = readBinaryScalarAsInt(inputStream, property.valueType, bigEndian);
                if ( property.name.equals("vertex_indices") || property.name.equals("vertex_index") ) {
                    indices.add(index);
                }
            }
            if ( property.name.equals("vertex_indices") || property.name.equals("vertex_index") ) {
                addFaceTriangles(indices, triangles);
>>>>>>> Stashed changes
            }
            addFaceTriangles(indices, triangles);
        }
<<<<<<< Updated upstream
        else if ( property.list ) {
            records.skipList(property);
=======
        else {
            skipBinaryScalar(inputStream, property.type);
        }
    }
}

static void skipBinaryElementRecord(
    InputStream& inputStream,
    const ReaderPlyElement& element,
    BOOLEAN bigEndian)
{
    for ( long int i = 0; i < element.properties.size(); i++ ) {
        const ReaderPlyProperty& property = element.properties.get(i);
        if ( property.isList ) {
            int count = readBinaryScalarAsInt(inputStream, property.countType, bigEndian);
            for ( int j = 0; j < count; j++ ) {
                skipBinaryScalar(inputStream, property.valueType);
            }
>>>>>>> Stashed changes
        }
        else {
            records.skip(property.type);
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
<<<<<<< Updated upstream
    long int i;
    int j;

    for ( i = 0; i < header.elements.size() && !records->failed(); i++ ) {
        const _ReaderPlyElement& element = header.elements.get(i);
        if ( element.name.equals("vertex") ) {
            vertices.ensureCapacity(element.count);
        }
        for ( j = 0; j < element.count && !records->failed(); j++ ) {
            records->begin();
            if ( element.name.equals("vertex") ) {
                vertices.add(readVertex(element, *records));
            }
            else if ( element.name.equals("face") ) {
                readFace(element, *records, &triangles);
            }
            else {
                records->skipRest(element);
=======
    const BOOLEAN binary = header.format != READER_PLY_ASCII;
    const BOOLEAN bigEndian = header.format == READER_PLY_BINARY_BIG_ENDIAN;

    for ( long int i = 0; i < header.elements.size(); i++ ) {
        const ReaderPlyElement& element = header.elements.get(i);
        if ( element.name.equals("vertex") ) {
            vertices.ensureCapacity(element.count);
        }

        for ( int j = 0; j < element.count; j++ ) {
            if ( binary ) {
                if ( element.name.equals("vertex") ) {
                    readVertexBinary(inputStream, element, bigEndian, &vertices);
                }
                else if ( element.name.equals("face") ) {
                    readFaceBinary(inputStream, element, bigEndian, &triangles);
                }
                else {
                    skipBinaryElementRecord(inputStream, element, bigEndian);
                }
            }
            else {
                String line;
                readPlyAsciiLine(inputStream, &line);
                if ( element.name.equals("vertex") ) {
                    readVertexAscii(element, line, &vertices);
                }
                else if ( element.name.equals("face") ) {
                    readFaceAscii(element, line, &triangles);
                }
                else {
                    skipAsciiElementRecord(element, line);
                }
>>>>>>> Stashed changes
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
    result->pointCloud = vertices;
    result->triangleMesh = buildTriangleMesh(vertices, triangles);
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
