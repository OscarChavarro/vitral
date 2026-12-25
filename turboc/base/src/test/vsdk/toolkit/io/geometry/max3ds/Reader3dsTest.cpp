#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/BufferedInputStream.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/geometry/max3ds/Reader3ds.h"
#include "vsdk/toolkit/media/image/Image.h"

// Port of java/base/src/test/vsdk/toolkit/io/geometry/max3ds/Reader3dsTest.java.
// C++ port notes: a failed read answers FALSE with its problem (Java throws),
// the 3DS data are written in order by `FileBytes`, which patches the length
// of each chunk when it ends (Java nests byte arrays), the events of the
// monitored reads are counted or written down as they arrive, and the sample
// files are not read in real mode DOS.

#define GEOMETRY_FOLDER VITRAL_REPOSITORY_ROOT "/etc/geometry"

static const double EPSILON = 1.0e-6;

/// The bytes of a 3DS file, little endian, with its chunks nested
class FileBytes {
public:
    enum { CAPACITY = 1024, DEPTH = 8 };
    unsigned char data[CAPACITY];
    int length;
    int starts[DEPTH];
    int depth;

    FileBytes(): length(0), depth(0)
    {
        memset(data, 0, CAPACITY);
    }

    void putShort(long value)
    {
        data[length++] = (unsigned char)(value & 0xff);
        data[length++] = (unsigned char)((value >> 8) & 0xff);
    }

    void putInt(int offset, long value)
    {
        int i;

        for ( i = 0; i < 4; i++ ) {
            data[offset + i] = (unsigned char)((value >> (8 * i)) & 0xff);
        }
    }

    void putFloat(float value)
    {
        FilePersistenceElement::float2byteArrayLE(data, length, value);
        length += 4;
    }

    void putByte(int value)
    {
        data[length++] = (unsigned char)value;
    }

    /// The text and its null character
    void putString(const char *text)
    {
        memcpy(data + length, text, strlen(text) + 1);
        length += (int)strlen(text) + 1;
    }

    /// Starts a chunk, whose length is written by `end`
    void begin(long id)
    {
        starts[depth++] = length;
        putShort(id);
        length += 4;
    }

    void end()
    {
        int start = starts[--depth];

        putInt(start + 2, length - start);
    }
};

/// Vertex i is at (i, 2i, 0)
static void
vertices(FileBytes *file, int count)
{
    int i;

    file->begin(0x4110L);
    file->putShort(count);
    for ( i = 0; i < count; i++ ) {
        file->putFloat((float)i);
        file->putFloat((float)(2 * i));
        file->putFloat(0);
    }
    file->end();
}

/// Vertex i has the coordinates (i, i + 0.5)
static void
uvs(FileBytes *file, int count)
{
    int i;

    file->begin(0x4140L);
    file->putShort(count);
    for ( i = 0; i < count; i++ ) {
        file->putFloat((float)i);
        file->putFloat((float)i + 0.5f);
    }
    file->end();
}

/// Starts a face list with the faces, before its sub-chunks; `end` ends it
static void
beginTriangles(FileBytes *file, const int *indexes, int count)
{
    int i;

    file->begin(0x4120L);
    file->putShort(count / 3);
    for ( i = 0; i < count; i++ ) {
        file->putShort(indexes[i]);
        if ( i % 3 == 2 ) {
            file->putShort(7);
        }
    }
}

static void
mapping(FileBytes *file, const char *material, const int *faces, int count)
{
    int i;

    file->begin(0x4130L);
    file->putString(material);
    file->putShort(count);
    for ( i = 0; i < count; i++ ) {
        file->putShort(faces[i]);
    }
    file->end();
}

/// Starts an object block with a triangle mesh; two `end`s end them
static void
beginObjectBlock(FileBytes *file, const char *name)
{
    file->begin(0x4000L);
    file->putString(name);
    file->begin(0x4100L);
}

static void
percentage(FileBytes *file, long id, int value)
{
    file->begin(id);
    file->begin(0x0030L);
    file->putShort(value);
    file->end();
    file->end();
}

static void
mapFilename(FileBytes *file, long id, const char *name)
{
    file->begin(id);
    file->begin(0xA300L);
    file->putString(name);
    file->end();
    file->end();
}

/**
Ambient as bytes, diffuse as floats, specular without a color, shininess
40, transparency over 100 %, two sided, a texture map, a bump map and a
second texture map.
*/
static void
material(FileBytes *file, const char *name, const char *texture)
{
    file->begin(0xAFFFL);
    file->begin(0xA000L);
    file->putString(name);
    file->end();
    file->begin(0xA010L);
    file->begin(0x0011L);
    file->putByte(255);
    file->putByte(0);
    file->putByte(0);
    file->end();
    file->end();
    file->begin(0xA020L);
    file->begin(0x0010L);
    file->putFloat(0.5f);
    file->putFloat(0.5f);
    file->putFloat(0.25f);
    file->end();
    file->end();
    file->begin(0xA030L);
    file->end();
    percentage(file, 0xA040L, 40);
    percentage(file, 0xA050L, 150);
    file->begin(0xA081L);
    file->end();
    file->begin(0xA200L);
    file->begin(0x0030L);
    file->putShort(100);
    file->end();
    file->begin(0xA300L);
    file->putString(texture);
    file->end();
    file->end();
    mapFilename(file, 0xA230L, "BUMP.JPG");
    mapFilename(file, 0xA33AL, "SECOND.JPG");
    file->begin(0xA087L);
    file->putFloat(1);
    file->end();
    file->end();
}

/// A file of one object with a triangle of three vertices, with or without uvs
static void
oneTriangle(FileBytes *file, const char *name, BOOLEAN withUvs)
{
    static const int triangle[] = {0, 1, 2};

    file->begin(0x4D4DL);
    file->begin(0x3D3DL);
    beginObjectBlock(file, name);
    vertices(file, 3);
    if ( withUvs ) {
        uvs(file, 3);
    }
    beginTriangles(file, triangle, 3);
    file->end();
    file->end();
    file->end();
    file->end();
    file->end();
}

static TriangleMesh *
meshOf(SimpleScene &scene, int body)
{
    return (TriangleMesh *)scene.getSimpleBodies().get(body)->getGeometry();
}

/// Reads the bytes with the texture images of the geometry folder
static BOOLEAN
importBytes(const FileBytes &file, const char *name, SimpleScene *scene, Reader3ds *reader)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(file.data, file.length);
    BOOLEAN read = reader->importEnvironment(source, GEOMETRY_FOLDER, name, scene);

    source->close();
    delete source;
    return read;
}

static BOOLEAN
contains(const String &text, const char *part)
{
    return strstr(text.c_str(), part) != NULL ? TRUE : FALSE;
}

/// Counts the starts of each label, and the skips and errors
class CountingSink : public PersistenceEventSink {
public:
    ArrayList<String> labelNames;
    ArrayList<long> labelCounts;
    long skips;
    long errors;
    PersistenceEvent last;

    CountingSink(): labelNames(), labelCounts(), skips(0), errors(0), last()
    {
    }

    virtual void accept(const PersistenceEvent &e)
    {
        long i;

        if ( e.getOperation() == PERSISTENCE_OP_LABEL_START ) {
            for ( i = 0; i < labelNames.size() && !labelNames.get(i).equals(e.getLabelName()); i++ ) {
            }
            if ( i == labelNames.size() ) {
                labelNames.add(e.getLabelName());
                labelCounts.add(0L);
            }
            labelCounts.get(i)++;
        }
        else if ( e.getOperation() == PERSISTENCE_OP_SKIP ) {
            skips++;
        }
        if ( e.hasError() ) {
            errors++;
        }
        last = e;
    }

    long labelCount(const char *name) const
    {
        long i;

        for ( i = 0; i < labelNames.size(); i++ ) {
            if ( labelNames.get(i).equals(name) ) {
                return labelCounts.get(i);
            }
        }
        return 0;
    }
};

/// Writes down each label start, indented by its depth, with its simple type and offset
class LabelSink : public PersistenceEventSink {
public:
    ArrayList<String> labels;
    ArrayList<int> depths;

    LabelSink(): labels(), depths() {}

    virtual void accept(const PersistenceEvent &e)
    {
        String text;
        String type;
        int depth;
        int i;

        if ( e.getOperation() != PERSISTENCE_OP_LABEL_START ) {
            return;
        }
        depth = e.getParentLabelId() < 0 ? 0 : depths.get(e.getParentLabelId()) + 1;
        while ( depths.size() <= e.getLabelId() ) {
            depths.add(0);
        }
        depths.get(e.getLabelId()) = depth;
        for ( i = 0; i < depth; i++ ) {
            text += "  ";
        }
        type = e.getLabelType().substring(e.getLabelType().lastIndexOf('.') + 1);
        text += e.getLabelName() + ":" + type + "@" + String::valueOf(e.getOffset());
        labels.add(text);
    }
};

TEST(Reader3dsTest, given_boxFile_when_importing_then_addsOneMeshWithTwelveTriangles)
{
    // 1. Arrange
    SimpleScene scene;
    TriangleMesh *mesh;
    double *minMax;

    // Action
    EnvironmentPersistence::importEnvironment(File(GEOMETRY_FOLDER "/box.3ds"), &scene);

    // Assert
    ASSERT_EQ(1L, scene.getSimpleBodies().size());
    mesh = meshOf(scene, 0);
    EXPECT_EQ(26, mesh->getNumVertices());
    EXPECT_EQ(12, mesh->getNumTriangles());
    EXPECT_EQ(0L, mesh->getMaterials().size());
    minMax = mesh->getMinMax();
    EXPECT_NEAR(-11.053442, minMax[0], 1.0e-5);
    EXPECT_NEAR(8.076481, minMax[5], 1.0e-5);
    delete[] minMax;
    EXPECT_EQ(1.0, mesh->getVertexUvs().get(0));
}

TEST(Reader3dsTest, given_meshWithMaterials_when_importing_then_ordersTrianglesByMaterial)
{
    // 1. Arrange
    static const int quad[] = {0, 1, 2, 0, 2, 3};
    static const int first[] = {0};
    static const int second[] = {1};
    static const double expectedUvs[] = {0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5};
    FileBytes file;
    SimpleScene scene;
    Reader3ds reader;
    TriangleMesh *mesh;
    SimpleMaterial *ghost;
    SimpleMaterial *red;
    int i;
    file.begin(0x4D4DL);
    file.begin(0x3D3DL);
    material(&file, "red", "TRIVIAL.JPG");
    beginObjectBlock(&file, "quad");
    vertices(&file, 4);
    uvs(&file, 4);
    beginTriangles(&file, quad, 6);
    mapping(&file, "ghost", first, 1);
    mapping(&file, "red", second, 1);
    file.end();
    file.end();
    file.end();
    file.end();
    file.end();

    // Action
    BOOLEAN read = importBytes(file, "quad.3ds", &scene, &reader);

    // Assert
    ASSERT_TRUE(read);
    mesh = meshOf(scene, 0);
    for ( i = 0; i < 6; i++ ) {
        EXPECT_EQ(quad[i], mesh->getTriangleIndexes().get(i));
    }
    ASSERT_EQ(8L, mesh->getVertexUvs().size());
    for ( i = 0; i < 8; i++ ) {
        EXPECT_NEAR(expectedUvs[i], mesh->getVertexUvs().get(i), EPSILON);
    }
    ASSERT_EQ(2L, mesh->getMaterialRanges().size());
    EXPECT_EQ(1, mesh->getMaterialRanges().get(0).get(0));
    EXPECT_EQ(0, mesh->getMaterialRanges().get(0).get(1));
    EXPECT_EQ(2, mesh->getMaterialRanges().get(1).get(0));
    EXPECT_EQ(1, mesh->getMaterialRanges().get(1).get(1));
    ASSERT_EQ(2L, mesh->getTextureRanges().size());
    EXPECT_EQ(1, mesh->getTextureRanges().get(0).get(0));
    EXPECT_EQ(0, mesh->getTextureRanges().get(0).get(1));
    EXPECT_EQ(2, mesh->getTextureRanges().get(1).get(0));
    EXPECT_EQ(2, mesh->getTextureRanges().get(1).get(1));

    ghost = mesh->getMaterials().get(0);
    EXPECT_NEAR(0.9, ghost->getDiffuse().g(), EPSILON);

    red = mesh->getMaterials().get(1);
    EXPECT_STREQ("red", red->getName().c_str());
    EXPECT_NEAR(1.0, red->getAmbient().r(), EPSILON);
    EXPECT_NEAR(0.0, red->getAmbient().g(), EPSILON);
    EXPECT_NEAR(0.25, red->getDiffuse().b(), EPSILON);
    EXPECT_NEAR(0.0, red->getSpecular().r(), EPSILON);
    EXPECT_NEAR(40.0, red->getPhongExponent(), EPSILON);
    EXPECT_NEAR(0.0, red->getOpacity(), EPSILON);
    EXPECT_TRUE(red->isDoubleSided());

    EXPECT_TRUE(mesh->getTextures().get(0) == NULL);
    ASSERT_TRUE(mesh->getTextures().get(1) != NULL);
    EXPECT_TRUE(mesh->getTextures().get(1)->getXSize() > 0);
    EXPECT_EQ(1L, scene.getImages().size());
}

TEST(Reader3dsTest, given_textureThatIsMissing_when_importing_then_usesATestPattern)
{
    // 1. Arrange
    static const int triangle[] = {0, 1, 2};
    static const int faces[] = {0};
    FileBytes file;
    SimpleScene scene;
    Reader3ds reader;
    Image *texture;
    file.begin(0x4D4DL);
    file.begin(0x3D3DL);
    material(&file, "stone", "MISSING.DDS");
    beginObjectBlock(&file, "triangle");
    vertices(&file, 3);
    uvs(&file, 3);
    beginTriangles(&file, triangle, 3);
    mapping(&file, "stone", faces, 1);
    file.end();
    file.end();
    file.end();
    file.end();
    file.end();

    // Action
    BOOLEAN read = importBytes(file, "stone.3ds", &scene, &reader);

    // Assert
    ASSERT_TRUE(read);
    texture = meshOf(scene, 0)->getTextures().get(0);
    ASSERT_TRUE(texture != NULL);
    EXPECT_EQ(64, texture->getXSize());
    EXPECT_EQ(64, texture->getYSize());
}

TEST(Reader3dsTest, given_twoFiles_when_theSecondHasNoUvs_then_itsUvsAreZero)
{
    // 1. Arrange
    FileBytes withUvs;
    FileBytes withoutUvs;
    SimpleScene scene;
    Reader3ds reader;
    long i;
    oneTriangle(&withUvs, "a", TRUE);
    oneTriangle(&withoutUvs, "b", FALSE);

    // Action
    importBytes(withUvs, "a.3ds", &scene, &reader);
    importBytes(withoutUvs, "b.3ds", &scene, &reader);

    // Assert
    EXPECT_EQ(1.0, meshOf(scene, 0)->getVertexUvs().get(2));
    ASSERT_EQ(6L, meshOf(scene, 1)->getVertexUvs().size());
    for ( i = 0; i < 6; i++ ) {
        EXPECT_EQ(0.0, meshOf(scene, 1)->getVertexUvs().get(i));
    }
}

TEST(Reader3dsTest, given_chunksThatAreNotGeometry_when_importing_then_skipsThem)
{
    // 1. Arrange
    static const int triangle[] = {0, 1, 2};
    FileBytes file;
    SimpleScene scene;
    Reader3ds reader;
    int i;
    file.begin(0x4D4DL);
    file.begin(0x0002L);
    file.putShort(3);
    file.end();
    file.begin(0x3D3DL);
    file.begin(0x2100L);
    file.begin(0x0011L);
    file.putByte(1);
    file.putByte(2);
    file.putByte(3);
    file.end();
    file.end();
    file.begin(0x4000L);
    file.putString("light");
    file.begin(0x4600L);
    file.putFloat(1);
    file.putFloat(2);
    file.putFloat(3);
    file.end();
    file.end();
    beginObjectBlock(&file, "quad");
    file.begin(0x4111L);
    file.putShort(0);
    file.end();
    vertices(&file, 3);
    beginTriangles(&file, triangle, 3);
    file.begin(0x4150L);
    file.putShort(1);
    file.end();
    file.end();
    file.end();
    file.end();
    file.end();
    file.begin(0xB000L);
    for ( i = 0; i < 10; i++ ) {
        file.putByte(0);
    }
    file.end();
    file.end();

    // Action
    BOOLEAN read = importBytes(file, "other.3ds", &scene, &reader);

    // Assert
    EXPECT_TRUE(read);
    ASSERT_EQ(1L, scene.getSimpleBodies().size());
    EXPECT_EQ(1, meshOf(scene, 0)->getNumTriangles());
}

TEST(Reader3dsTest, given_fileShorterThanItsLength_when_importing_then_readsWhatItHas)
{
    // 1. Arrange
    FileBytes file;
    SimpleScene scene;
    Reader3ds reader;
    oneTriangle(&file, "a", FALSE);
    file.putInt(2, file.length + 100L);

    // Action
    BOOLEAN read = importBytes(file, "short.3ds", &scene, &reader);

    // Assert
    EXPECT_TRUE(read);
    EXPECT_EQ(1L, scene.getSimpleBodies().size());
}

TEST(Reader3dsTest, given_otherFormat_when_importing_then_fails)
{
    // 1. Arrange
    FileBytes file;
    SimpleScene scene;
    Reader3ds reader;
    file.begin(0x1234L);
    file.putShort(0);
    file.end();

    // Action
    BOOLEAN read = importBytes(file, "other.bin", &scene, &reader);

    // Assert
    EXPECT_FALSE(read);
    EXPECT_EQ((int)PERSISTENCE_OK, reader.getReadStatus());
    EXPECT_TRUE(contains(reader.getReadProblem(), "other.bin"));
}

TEST(Reader3dsTest, given_mappingOfAMissingTriangle_when_importing_then_fails)
{
    // 1. Arrange
    static const int triangle[] = {0, 1, 2};
    static const int faces[] = {0, 5};
    FileBytes file;
    SimpleScene scene;
    Reader3ds reader;
    file.begin(0x4D4DL);
    file.begin(0x3D3DL);
    beginObjectBlock(&file, "a");
    vertices(&file, 3);
    beginTriangles(&file, triangle, 3);
    mapping(&file, "red", faces, 2);
    file.end();
    file.end();
    file.end();
    file.end();
    file.end();

    // Action
    BOOLEAN read = importBytes(file, "bad.3ds", &scene, &reader);

    // Assert
    EXPECT_FALSE(read);
    EXPECT_TRUE(contains(reader.getReadProblem(), "triangle 5"));
    EXPECT_EQ(0L, scene.getSimpleBodies().size());
}

TEST(Reader3dsTest, given_sampleFile_when_importingASequentialElement_then_matchesTheFile)
{
#ifdef TURBO_C_8086_REAL_MODE_ENABLED
    GTEST_SKIP();
#endif
    // 1. Arrange
    static unsigned char bytes[2048];
    SimpleScene fromFile;
    SimpleScene fromStream;
    Reader3ds reader;
    long size = 0;
    long i;
    FilePersistenceElement *file =
        FilePersistenceElement::open(GEOMETRY_FOLDER "/f17.3ds", FilePersistenceElement::OPEN_READ);
    ASSERT_TRUE(file != NULL);
    ASSERT_EQ((int)PERSISTENCE_OK, file->length(&size));
    ASSERT_TRUE(size <= 2048L);
    ASSERT_EQ((int)PERSISTENCE_OK, file->readBytes(bytes, 0, (int)size));
    file->close();
    delete file;

    // Action
    EnvironmentPersistence::importEnvironment(File(GEOMETRY_FOLDER "/f17.3ds"), &fromFile);
    ByteArrayInputStream input(bytes, (int)size);
    BufferedInputStream buffered(&input);
    FilePersistenceElement sequential(&buffered);
    EXPECT_FALSE(sequential.isSeekable());
    BOOLEAN read = reader.importEnvironment(&sequential, GEOMETRY_FOLDER, "f17.3ds", &fromStream);

    // Assert
    ASSERT_TRUE(read);
    ASSERT_EQ(1L, fromFile.getSimpleBodies().size());
    ArrayList<double> &expected = meshOf(fromFile, 0)->getVertexPositions();
    ArrayList<double> &actual = meshOf(fromStream, 0)->getVertexPositions();
    ASSERT_EQ(expected.size(), actual.size());
    for ( i = 0; i < expected.size(); i++ ) {
        EXPECT_EQ(expected.get(i), actual.get(i));
    }
    EXPECT_EQ(76, meshOf(fromStream, 0)->getNumTriangles());
}

TEST(Reader3dsTest, given_sampleFile_when_readingMonitored_then_labelsEachElementAndNamesTheBodies)
{
#ifdef TURBO_C_8086_REAL_MODE_ENABLED
    GTEST_SKIP();
#endif
    // 1. Arrange
    static const char *const names[] = {
        "objhide", "objutter", "objhoofs", "objface", "objhorns", "objtail"};
    CountingSink events;
    SimpleScene scene;
    Reader3ds reader;
    int i;
    FilePersistenceElement *file =
        FilePersistenceElement::open(GEOMETRY_FOLDER "/cow.3ds", FilePersistenceElement::OPEN_READ);
    ASSERT_TRUE(file != NULL);
    MonitoredPersistenceElement source(file, &events);

    // Action
    BOOLEAN read = reader.read(&source, "cow.3ds", NULL, &scene);
    source.close();
    delete file;

    // Assert
    EXPECT_TRUE(read);
    ASSERT_EQ(6L, scene.getSimpleBodies().size());
    for ( i = 0; i < 6; i++ ) {
        EXPECT_STREQ(names[i], scene.getSimpleBodies().get(i)->getName().c_str());
    }
    EXPECT_EQ(1L, events.labelCount("scene"));
    EXPECT_EQ(1L, events.labelCount("editor"));
    EXPECT_EQ(7L, events.labelCount("material"));
    EXPECT_EQ(6L, events.labelCount("object"));
    EXPECT_EQ(6L, events.labelCount("triangleMesh"));
    EXPECT_EQ(6L, events.labelCount("vertices"));
    EXPECT_EQ(3100L, events.labelCount("vertex"));
    EXPECT_EQ(6L, events.labelCount("faces"));
    EXPECT_EQ(5804L, events.labelCount("face"));
    EXPECT_EQ(7L, events.labelCount("materialMapping"));
    EXPECT_EQ(0L, events.labelCount("texCoords"));
    EXPECT_TRUE(events.skips > 0);
    EXPECT_EQ(0L, events.errors);
    EXPECT_TRUE(events.last.getOperation() == PERSISTENCE_OP_CLOSE);
    EXPECT_EQ(121492L, events.last.getOffset());
}

TEST(Reader3dsTest, given_smallFile_when_readingMonitored_then_labelsNestEachChunk)
{
    // 1. Arrange
    static const char *const expected[] = {
        "chunk:_Reader3dsChunk@0",
        "  header:_Reader3dsChunk@0",
        "  scene:SimpleScene@6",
        "    chunk:_Reader3dsChunk@6",
        "      header:_Reader3dsChunk@6",
        "      editor:SimpleScene@12",
        "        chunk:_Reader3dsChunk@12",
        "          header:_Reader3dsChunk@12",
        "        chunk:_Reader3dsChunk@20",
        "          header:_Reader3dsChunk@20",
        "          object:SimpleBody@26",
        "            chunk:_Reader3dsChunk@28",
        "              header:_Reader3dsChunk@28",
        "              triangleMesh:TriangleMesh@34",
        "                chunk:_Reader3dsChunk@34",
        "                  header:_Reader3dsChunk@34",
        "                  vertices:Vector3Dd[]@40",
        "                    vertex:Vector3Dd@42",
        "                chunk:_Reader3dsChunk@54",
        "                  header:_Reader3dsChunk@54",
        "                  faces:int[][]@60",
        "                    face:int[]@62",
        "                    chunk:_Reader3dsChunk@70",
        "                      header:_Reader3dsChunk@70",
        "                      materialMapping:_Reader3dsMaterialMapping@76"};
    static const int triangle[] = {0, 0, 0};
    static const int faces[] = {0};
    FileBytes file;
    LabelSink sink;
    SimpleScene scene;
    Reader3ds reader;
    int i;
    file.begin(0x4D4DL);
    file.begin(0x3D3DL);
    file.begin(0x2100L);
    file.putShort(1);
    file.end();
    beginObjectBlock(&file, "a");
    vertices(&file, 1);
    beginTriangles(&file, triangle, 3);
    mapping(&file, "red", faces, 1);
    file.end();
    file.end();
    file.end();
    file.end();
    file.end();
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(file.data, file.length);
    MonitoredPersistenceElement source(bytes, &sink);

    // Action
    reader.read(&source, "small.3ds", NULL, &scene);

    // Assert
    ASSERT_EQ(25L, sink.labels.size());
    for ( i = 0; i < 25; i++ ) {
        EXPECT_STREQ(expected[i], sink.labels.get(i).c_str());
    }
    ASSERT_EQ(1L, scene.getSimpleBodies().size());
    EXPECT_STREQ("a", scene.getSimpleBodies().get(0)->getName().c_str());
    source.close();
    delete bytes;
}

VITRAL_TEST_MAIN()
