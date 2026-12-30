#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <string.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/File.h"
#include "java/io/TemporaryFile.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPly.h"

// C++ port note: where Java throws, the turboc reader answers NULL with the
// problem, so the broken streams are checked through the problem text.

// The bytes of a PLY stream, written in a byte order.
class PlyBytes {
  public:
    unsigned char data[2048];
    int length;
    BOOLEAN bigEndian;

    PlyBytes(BOOLEAN bigEndian) : length(0), bigEndian(bigEndian) {}

    void text(const char* text)
    {
        int size = (int)strlen(text);
        memcpy(data + length, text, size);
        length += size;
    }

    // The low bytes of the integer, in the byte order.
    void integer(unsigned long value, int size)
    {
        int i;
        for ( i = 0; i < size; i++ ) {
            int shift = 8 * (bigEndian ? size - 1 - i : i);
            data[length++] = (unsigned char)((value >> shift) & 0xff);
        }
    }

    // The bytes of the host value, in the byte order.
    void raw(const void* value, int size)
    {
        unsigned short one = 1;
        BOOLEAN hostBig = *((unsigned char*)&one) == 0;
        const unsigned char* bytes = (const unsigned char*)value;
        int i;
        for ( i = 0; i < size; i++ ) {
            data[length++] = bytes[bigEndian == hostBig ? i : size - 1 - i];
        }
    }

    void real(float value) { raw(&value, (int)sizeof(value)); }
    void real(double value) { raw(&value, (int)sizeof(value)); }
};

static ReaderPlyResult* readPly(const PlyBytes& bytes, String* problem)
{
    ByteArrayInputStream input(bytes.data, bytes.length);
    return ReaderPly::importGeometry(input, problem);
}

static ReaderPlyResult* readPly(const char* text)
{
    PlyBytes bytes(FALSE);
    bytes.text(text);
    return readPly(bytes, 0);
}

static BOOLEAN hasIndexes(TriangleMesh* mesh, const int* expected, int count)
{
    int i;
    if ( mesh == 0 || mesh->getTriangleIndexes().size() != count ) {
        return FALSE;
    }
    for ( i = 0; i < count; i++ ) {
        if ( mesh->getTriangleIndexes().get(i) != expected[i] ) {
            return FALSE;
        }
    }
    return TRUE;
}

// The point as the file has it: the reader turns (x, y, z) into (x, -z, y).
static BOOLEAN isPoint(const Vector3Dd& point, double x, double y, double z)
{
    return point.x() - x < 1e-12 && x - point.x() < 1e-12 &&
           point.y() + z < 1e-12 && -z - point.y() < 1e-12 &&
           point.z() - y < 1e-12 && y - point.z() < 1e-12;
}

// Five vertices with a scalar of each type before x, y and z and a list to
// skip, an element to skip, and three faces between two scalars.
static void binaryPly(PlyBytes* data)
{
    static const int faces[3][5] = {{3, 0, 1, 2}, {4, 0, 2, 3, 4}, {3, 1, 2, 7}};
    int i;
    int j;

    data->text("ply\nformat binary_");
    data->text(data->bigEndian ? "big" : "little");
    data->text("_endian 1.0\n"
        "element vertex 5\n"
        "property char a\nproperty uchar b\nproperty short c\n"
        "property ushort d\nproperty int e\nproperty uint f\n"
        "property float x\nproperty double y\nproperty float32 z\n"
        "property list uint8 int16 skipme\n"
        "element edge 2\n"
        "property int32 v1\nproperty int32 v2\n"
        "property list ushort float64 w\n"
        "element face 3\n"
        "property int8 g\n"
        "property list uchar int32 vertex_indices\n"
        "property uint16 h\n"
        "end_header\n");
    for ( i = 0; i < 5; i++ ) {
        data->integer((unsigned long)-5L, 1);
        data->integer(250, 1);
        data->integer((unsigned long)-300L, 2);
        data->integer(60000UL, 2);
        data->integer((unsigned long)-70000L, 4);
        data->integer(4000000000UL, 4);
        data->real((float)i);
        data->real((double)(i * 0.5));
        data->real((float)(-i * 0.25));
        data->integer(2, 1);
        data->integer((unsigned long)-1L, 2);
        data->integer(2, 2);
    }
    for ( i = 0; i < 2; i++ ) {
        data->integer((unsigned long)i, 4);
        data->integer((unsigned long)(i + 1), 4);
        data->integer(1, 2);
        data->real(3.5);
    }
    for ( i = 0; i < 3; i++ ) {
        data->integer((unsigned long)-1L, 1);
        data->integer((unsigned long)faces[i][0], 1);
        for ( j = 1; j <= faces[i][0]; j++ ) {
            data->integer((unsigned long)faces[i][j], 4);
        }
        data->integer(65535UL, 2);
    }
}

TEST(ReaderPlyTest, given_polygons_when_reading_then_makesFansAndDropsOutOfRangeIndices)
{
    // 1. Arrange
    static const int expected[6] = {0, 1, 2, 0, 2, 3};
    const char* source = "ply\nformat ascii 1.0\nelement vertex 4\n"
        "property float x\nproperty float y\nproperty float z\n"
        "element face 2\nproperty list uchar int vertex_indices\n"
        "end_header\n0 0 0\n1 0 0\n1 1 0\n0 1 0\n"
        "4 0 1 2 3\n3 0 1 -1\n";

    // Action
    ReaderPlyResult* result = readPly(source);

    // Assert
    ASSERT_NE(result, (ReaderPlyResult*)0);
    EXPECT_EQ(result->getPointCloud().size(), 4);
    EXPECT_DOUBLE_EQ(result->getPointCloud().get(2).z(), 1.0);
    EXPECT_TRUE(hasIndexes(result->getTriangleMesh(), expected, 6));
    delete result;
}

TEST(ReaderPlyTest, given_asciiWithOtherProperties_when_reading_then_usesOnlyPositionsAndIndices)
{
    // 1. Arrange
    static const int expected[6] = {0, 1, 2, 0, 2, 3};
    const char* source =
        "ply\r\nFORMAT ascii 1.0\r\ncomment by hand\r\n"
        "obj_info none\r\nelement vertex 4\r\nproperty float x\r\n"
        "property float y\r\nproperty float z\r\nproperty uchar red\r\n"
        "property list uchar int extra\r\nelement material 1\r\n"
        "property list uchar float data\r\nelement face 3\r\n"
        "property uchar flags\r\nproperty list uchar int vertex_index\r\n"
        "property list uchar float texcoord\r\nEND_HEADER\r\n"
        "0 0 0 255 2 7 8\r\n1 0 0 1 0\r\n1 1 0 2 1 9\r\n0 1\r\n"
        "2 0.5 0.25\r\n"
        "1 4 0 1 2 3 2 0.1 0.2\r\n7 3 0 1 9\r\n1 2 2 3\r\n";

    // Action
    ReaderPlyResult* result = readPly(source);

    // Assert
    ASSERT_NE(result, (ReaderPlyResult*)0);
    EXPECT_EQ(result->getPointCloud().size(), 4);
    EXPECT_TRUE(isPoint(result->getPointCloud().get(2), 1, 1, 0));
    EXPECT_TRUE(isPoint(result->getPointCloud().get(3), 0, 1, 0));
    TriangleMesh* mesh = result->getTriangleMesh();
    ASSERT_NE(mesh, (TriangleMesh*)0);
    EXPECT_TRUE(hasIndexes(mesh, expected, 6));
    EXPECT_STREQ(mesh->getName().c_str(), "PLY mesh");
    EXPECT_EQ(mesh->getVertexNormals().size(), 12);
    ASSERT_EQ(mesh->getMaterialRanges().size(), 1);
    EXPECT_EQ(mesh->getMaterialRanges().get(0).get(0), 0);
    EXPECT_EQ(mesh->getMaterialRanges().get(0).get(1), 0);
    delete result;
}

TEST(ReaderPlyTest, given_binaryFiles_when_reading_then_decodesEachTypeInBothByteOrders)
{
    static const int expected[9] = {0, 1, 2, 0, 2, 3, 0, 3, 4};
    int order;
    int i;

    for ( order = 0; order < 2; order++ ) {
        // 1. Arrange
        PlyBytes source(order == 1);
        binaryPly(&source);

        // Action
        ReaderPlyResult* result = readPly(source, 0);

        // Assert
        ASSERT_NE(result, (ReaderPlyResult*)0);
        ASSERT_EQ(result->getPointCloud().size(), 5);
        for ( i = 0; i < 5; i++ ) {
            EXPECT_TRUE(isPoint(result->getPointCloud().get(i), i, i * 0.5, -i * 0.25));
        }
        EXPECT_TRUE(hasIndexes(result->getTriangleMesh(), expected, 9));
        delete result;
    }
}

TEST(ReaderPlyTest, given_noUsableFaces_when_reading_then_hasOnlyThePointCloud)
{
    // 1. Arrange
    const char* points = "ply\nformat ascii 1.0\nelement vertex 2\n"
        "property float x\nproperty float y\nproperty float z\n"
        "end_header\n1 2 3\n4 5 6\n";
    const char* outOfRange = "ply\nformat ascii 1.0\nelement vertex 3\n"
        "property float x\nproperty float y\nproperty float z\n"
        "element face 1\nproperty list uchar int vertex_indices\n"
        "end_header\n0 0 0\n1 0 0\n0 1 0\n3 0 1 5\n";

    // Action
    ReaderPlyResult* pointsResult = readPly(points);
    ReaderPlyResult* outOfRangeResult = readPly(outOfRange);

    // Assert
    ASSERT_NE(pointsResult, (ReaderPlyResult*)0);
    ASSERT_NE(outOfRangeResult, (ReaderPlyResult*)0);
    EXPECT_EQ(pointsResult->getPointCloud().size(), 2);
    EXPECT_TRUE(isPoint(pointsResult->getPointCloud().get(1), 4, 5, 6));
    EXPECT_EQ(pointsResult->getTriangleMesh(), (TriangleMesh*)0);
    EXPECT_EQ(outOfRangeResult->getPointCloud().size(), 3);
    EXPECT_EQ(outOfRangeResult->getTriangleMesh(), (TriangleMesh*)0);
    delete pointsResult;
    delete outOfRangeResult;
}

TEST(ReaderPlyTest, given_sampleFile_when_importingTheEnvironment_then_addsItsMesh)
{
    // 1. Arrange
    File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/mug.ply");
    SimpleScene scene;

    // Action
    ReaderPly::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    Geometry* geometry = scene.getSimpleBodies().get(0)->getGeometry();
    ASSERT_TRUE(geometry->instanceOf(TriangleMesh::CLASS));
    TriangleMesh* mesh = (TriangleMesh*)geometry;
    EXPECT_EQ(mesh->getNumVertices(), 1725);
    EXPECT_EQ(mesh->getNumTriangles(), 3450);
    EXPECT_FALSE(scene.getSimpleBodies().get(0)->getMaterial()->isDoubleSided());
}

TEST(ReaderPlyTest, given_fileWithoutFaces_when_importingTheEnvironment_then_addsNoBody)
{
    // 1. Arrange
    TemporaryFile file;
    const char* source = "ply\nformat ascii 1.0\nelement vertex 1\n"
        "property float x\nend_header\n1\n";
    file.write((const unsigned char*)source, (int)strlen(source));
    SimpleScene scene;

    // Action
    ReaderPly::importEnvironment(File(file.name()), &scene);

    // Assert
    EXPECT_TRUE(scene.getSimpleBodies().isEmpty());
}

TEST(ReaderPlyTest, given_brokenStreams_when_reading_then_returnsTheProblem)
{
    // 1. Arrange
    const char* streams[11] = {
        "solid\n",
        "",
        "ply\nformat utf8 1.0\nend_header\n",
        "ply\nformat ascii 1.0\nelement vertex 1\n",
        "ply\nformat\n",
        "ply\nelement vertex\n",
        "ply\nelement vertex 1\nproperty float\n",
        "ply\nelement face 1\nproperty list uchar vertex_indices\n",
        "ply\nformat ascii 1.0\nelement vertex 2\nproperty float x\nend_header\n1\n",
        0,
        "ply\nformat binary_little_endian 1.0\nelement vertex 1\n"
            "property half x\nend_header\n12\n"
    };
    const char* problems[11] = {"not a PLY", "not a PLY", "unsupported PLY format",
        "before end_header", "malformed", "malformed", "malformed",
        "malformed", "ends before its data", "ends before its data",
        "\"half\" is not supported"};
    int i;

    for ( i = 0; i < 11; i++ ) {
        PlyBytes bytes(FALSE);
        if ( streams[i] != 0 ) {
            bytes.text(streams[i]);
        }
        else {
            binaryPly(&bytes);
            bytes.length--;
        }
        String problem;

        // Action
        ReaderPlyResult* result = readPly(bytes, &problem);

        // Assert
        EXPECT_EQ(result, (ReaderPlyResult*)0);
        EXPECT_TRUE(strstr(problem.c_str(), problems[i]) != 0);
        delete result;
    }
}

VITRAL_TEST_MAIN()
