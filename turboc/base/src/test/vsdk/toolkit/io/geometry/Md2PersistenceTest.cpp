#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"
#include "vsdk/toolkit/io/geometry/Md2Persistence.h"
#include "vsdk/toolkit/media/image/Image.h"

// Port of java/base/src/test/vsdk/toolkit/io/geometry/Md2PersistenceTest.java.
// C++ port notes: a failed read answers FALSE with its status (Java throws),
// the events of the monitored reads are counted or written down as they
// arrive by the sinks of the tests (Java keeps them in a list), and the
// sample model (some 900 KB of frames) is not read in real mode DOS.

#define MD2_FOLDER VITRAL_REPOSITORY_ROOT "/etc/md2/"

/// Bytes of an MD2 file, little endian
class ModelBytes {
public:
    enum { CAPACITY = 256 };
    unsigned char data[CAPACITY];
    int length;

    ModelBytes(): length(0)
    {
        memset(data, 0, CAPACITY);
    }

    void putInt(long value)
    {
        int i;

        for ( i = 0; i < 4; i++ ) {
            data[length++] = (unsigned char)((value >> (8 * i)) & 0xff);
        }
    }

    void putShort(long value)
    {
        data[length++] = (unsigned char)(value & 0xff);
        data[length++] = (unsigned char)((value >> 8) & 0xff);
    }

    void putFloat(float value)
    {
        FilePersistenceElement::float2byteArrayLE(data, length, value);
        length += 4;
    }

    /// The text, padded with zeros to the size
    void putName(const char *text, int size)
    {
        memcpy(data + length, text, strlen(text));
        length += size;
    }

    void putByte(int value)
    {
        data[length++] = (unsigned char)value;
    }
};

/**
A model of one skin of 32x32, two texture coordinates, one triangle, one
frame of two vertices, a triangle strip and a fan.
*/
static void
smallModel(int numSkins, ModelBytes *model)
{
    static const int frameBytes[] = {1, 2, 255, 7, 0, 0, 0, 161};
    long skins = 68;
    long texCoords = skins + 64 * numSkins;
    long triangles = texCoords + 8;
    long frames = triangles + 12;
    long commands = frames + 48;
    int i;

    model->putInt(844121161L);
    model->putInt(8);
    model->putInt(32);
    model->putInt(32);
    model->putInt(48);
    model->putInt(numSkins);
    model->putInt(2);
    model->putInt(2);
    model->putInt(1);
    model->putInt(9);
    model->putInt(1);
    model->putInt(skins);
    model->putInt(texCoords);
    model->putInt(triangles);
    model->putInt(frames);
    model->putInt(commands);
    model->putInt(256);
    for ( i = 0; i < numSkins; i++ ) {
        model->putName("models/skin.pcx", 64);
    }
    model->putShort(-8);
    model->putShort(16);
    model->putShort(32);
    model->putShort(64);
    model->putShort(0);
    model->putShort(1);
    model->putShort(65535L);
    model->putShort(1);
    model->putShort(0);
    model->putShort(1);
    model->putFloat(1);
    model->putFloat(2);
    model->putFloat(0.5f);
    model->putFloat(10);
    model->putFloat(0);
    model->putFloat(-1);
    model->putName("stand01", 16);
    for ( i = 0; i < 8; i++ ) {
        model->putByte(frameBytes[i]);
    }
    model->putInt(2);
    model->putFloat(0.25f);
    model->putFloat(0.5f);
    model->putInt(0);
    model->putFloat(0.75f);
    model->putFloat(1);
    model->putInt(1);
    model->putInt(-1);
    model->putFloat(0);
    model->putFloat(0);
    model->putInt(1);
    model->putInt(0);
}

enum { HEADER_SIZE = 68, FRAME_SIZE = 12 + 12 + 16 + 3 * 4 };

/**
An MD2 file of three vertices and one frame, without skins, texture
coordinates or triangles, whose OpenGL commands are a fan, then a strip,
then the count of zero that ends them.
*/
static void
fanThenStripModel(ModelBytes *model)
{
    static const long counts[] = {-3, 3, 0};
    long glCommandsSize = 4 + 3 * 12 + 4 + 3 * 12 + 4;
    long size = HEADER_SIZE + FRAME_SIZE + glCommandsSize;
    long header[17];
    int i;
    int c;
    int k;

    header[0] = 844121161L;
    header[1] = 8;
    header[2] = 64;
    header[3] = 64;
    header[4] = FRAME_SIZE;
    header[5] = 0;
    header[6] = 3;
    header[7] = 0;
    header[8] = 0;
    header[9] = glCommandsSize / 4;
    header[10] = 1;
    header[11] = HEADER_SIZE;
    header[12] = HEADER_SIZE;
    header[13] = HEADER_SIZE;
    header[14] = HEADER_SIZE;
    header[15] = HEADER_SIZE + FRAME_SIZE;
    header[16] = size;
    for ( i = 0; i < 17; i++ ) {
        model->putInt(header[i]);
    }
    for ( k = 0; k < 3; k++ ) {
        model->putFloat(1);
    }
    model->length = HEADER_SIZE + FRAME_SIZE;
    for ( c = 0; c < 3; c++ ) {
        model->putInt(counts[c]);
        for ( i = 0; i < labs(counts[c]); i++ ) {
            model->putFloat(0);
            model->putFloat(0);
            model->putInt(i);
        }
    }
}

static BOOLEAN
writeFile(const String &path, const unsigned char *data, int length)
{
    FILE *out = fopen(path.c_str(), "wb");

    if ( out == NULL ) {
        return FALSE;
    }
    fwrite(data, 1, (size_t)length, out);
    fclose(out);
    return TRUE;
}

/// Reads the model from a file, as Java's `read(byte[], String)`
static BOOLEAN
readModel(const ModelBytes &model, int length, const char *texture, Md2Mesh *mesh,
          Md2Persistence *persistence)
{
    const String path = vitralTestTempDir() + "md2test.md2";
    BOOLEAN read;

    if ( !writeFile(path, model.data, length) ) {
        return FALSE;
    }
    read = persistence->read(path.c_str(), texture, mesh);
    remove(path.c_str());
    return read;
}

static BOOLEAN
sameInts(const ArrayList<int> &list, int a, int b, int c)
{
    return list.size() == 3 && list.get(0) == a && list.get(1) == b && list.get(2) == c;
}

static long
verticesOf(const ArrayList< ArrayList<int> > &commands)
{
    long count = 0;
    long i;

    for ( i = 0; i < commands.size(); i++ ) {
        count += commands.get(i).size();
    }
    return count;
}

/// Counts the reads of each data type and the starts of each label
class CountingSink : public PersistenceEventSink {
public:
    long reads[PERSISTENCE_NONE + 1];
    ArrayList<String> labelNames;
    ArrayList<long> labelCounts;
    long seeks;
    long skips;
    long errors;
    PersistenceEvent last;

    CountingSink(): labelNames(), labelCounts(), seeks(0), skips(0), errors(0), last()
    {
        int i;

        for ( i = 0; i <= PERSISTENCE_NONE; i++ ) {
            reads[i] = 0;
        }
    }

    virtual void accept(const PersistenceEvent &e)
    {
        long i;

        if ( e.getOperation() == PERSISTENCE_OP_READ ) {
            reads[e.getDataType()]++;
        }
        else if ( e.getOperation() == PERSISTENCE_OP_LABEL_START ) {
            for ( i = 0; i < labelNames.size() && !labelNames.get(i).equals(e.getLabelName()); i++ ) {
            }
            if ( i == labelNames.size() ) {
                labelNames.add(e.getLabelName());
                labelCounts.add(0L);
            }
            labelCounts.get(i)++;
        }
        else if ( e.getOperation() == PERSISTENCE_OP_SEEK ) {
            seeks++;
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

/// Writes down each label start, indented by its depth, with its type and offset
class LabelSink : public PersistenceEventSink {
public:
    ArrayList<String> labels;
    ArrayList<int> depths;

    LabelSink(): labels(), depths() {}

    virtual void accept(const PersistenceEvent &e)
    {
        String text;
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
        text += e.getLabelName() + ":" + e.getLabelType() + "@" + String::valueOf(e.getOffset());
        labels.add(text);
    }
};

TEST(Md2PersistenceTest, given_sampleModel_when_reading_then_hasItsFramesAndCommands)
{
#ifdef TURBO_C_8086_REAL_MODE_ENABLED
    GTEST_SKIP();
#endif
    // 1. Arrange
    Md2Mesh mesh;
    Md2Persistence persistence;

    // Action
    BOOLEAN read = persistence.read(MD2_FOLDER "samourai.md2", MD2_FOLDER "samourai.jpg", &mesh,
                                    2.0);

    // Assert
    ASSERT_TRUE(read);
    EXPECT_EQ(365L, mesh.getNumVertices());
    EXPECT_EQ(2L * 307, mesh.getTexCoords().size());
    EXPECT_EQ(2L * 634, mesh.getTriangles().size());
    EXPECT_EQ(198L, mesh.getFrameVertices().size());
    EXPECT_EQ(198L, mesh.getFrameNames().size());
    EXPECT_EQ(32L, mesh.getGlCmdVertIndexStrip().size());
    EXPECT_EQ(208L, mesh.getGlCmdTexCoordsFan().size());
    ASSERT_EQ(1L, mesh.getSkins().size());
    EXPECT_TRUE(mesh.getSkins().get(0) != NULL);
    delete mesh.getSkins().get(0);
}

TEST(Md2PersistenceTest, given_sampleModel_when_readingMonitored_then_reportsEachFieldOnce)
{
#ifdef TURBO_C_8086_REAL_MODE_ENABLED
    GTEST_SKIP();
#endif
    // 1. Arrange
    CountingSink events;
    Md2Mesh mesh;
    Md2Persistence persistence;
    FilePersistenceElement *file =
        FilePersistenceElement::open(MD2_FOLDER "samourai.md2", FilePersistenceElement::OPEN_READ);
    ASSERT_TRUE(file != NULL);
    MonitoredPersistenceElement source(file, &events);

    // Action
    BOOLEAN read = persistence.read(&source, NULL, &mesh);
    source.close();
    delete file;

    // Assert
    long commands = mesh.getGlCmdVertIndexStrip().size() + mesh.getGlCmdVertIndexFan().size();
    long commandVertices = verticesOf(mesh.getGlCmdVertIndexStrip()) + verticesOf(mesh.getGlCmdVertIndexFan());
    int type;
    EXPECT_TRUE(read);
    EXPECT_EQ(3583L, commands + 3 * commandVertices + 1);
    EXPECT_EQ(17 + commands + 1 + commandVertices, events.reads[PERSISTENCE_INT32]);
    EXPECT_EQ(2L * 307, events.reads[PERSISTENCE_INT16]);
    EXPECT_EQ(2L * 634 * 3, events.reads[PERSISTENCE_UINT16]);
    EXPECT_EQ(198L * 6 + 2 * commandVertices, events.reads[PERSISTENCE_FLOAT32]);
    EXPECT_EQ(198L, events.reads[PERSISTENCE_FIXED_ASCII_STRING]);
    EXPECT_EQ(198L * 365 * 4, events.reads[PERSISTENCE_UINT8]);
    for ( type = 0; type <= PERSISTENCE_NONE; type++ ) {
        if ( type != PERSISTENCE_INT32 && type != PERSISTENCE_INT16 && type != PERSISTENCE_UINT16 &&
             type != PERSISTENCE_FLOAT32 && type != PERSISTENCE_FIXED_ASCII_STRING &&
             type != PERSISTENCE_UINT8 ) {
            EXPECT_EQ(0L, events.reads[type]);
        }
    }
    EXPECT_EQ(17L, events.labelNames.size());
    EXPECT_EQ(1L, events.labelCount("header"));
    EXPECT_EQ(1L, events.labelCount("skinNames"));
    EXPECT_EQ(1L, events.labelCount("texCoords"));
    EXPECT_EQ(307L, events.labelCount("texCoord"));
    EXPECT_EQ(1L, events.labelCount("triangles"));
    EXPECT_EQ(634L, events.labelCount("triangle"));
    EXPECT_EQ(634L, events.labelCount("vertexIndices"));
    EXPECT_EQ(634L, events.labelCount("texCoordIndices"));
    EXPECT_EQ(1L, events.labelCount("frames"));
    EXPECT_EQ(198L, events.labelCount("frame"));
    EXPECT_EQ(198L, events.labelCount("scale"));
    EXPECT_EQ(198L, events.labelCount("translate"));
    EXPECT_EQ(198L, events.labelCount("name"));
    EXPECT_EQ(198L, events.labelCount("vertices"));
    EXPECT_EQ(198L * 365, events.labelCount("vertex"));
    EXPECT_EQ(1L, events.labelCount("glCommands"));
    EXPECT_EQ(commands + 1, events.labelCount("glCommand"));
    EXPECT_EQ(6L, events.seeks);
    EXPECT_EQ(0L, events.skips);
    EXPECT_EQ(0L, events.errors);
    EXPECT_TRUE(events.last.getOperation() == PERSISTENCE_OP_CLOSE);
    EXPECT_EQ(320236L, events.last.getOffset());
}

TEST(Md2PersistenceTest, given_smallModel_when_readingMonitored_then_labelsNestEachPart)
{
    // 1. Arrange
    static const char *const expected[] = {
        "header:vsdk.toolkit.environment.geometry.surface.Md2Mesh@0",
        "skinNames:java.lang.String[]@68",
        "  skinName:java.lang.String@68",
        "texCoords:vsdk.toolkit.common.linealAlgebra.Vector2Dd[]@132",
        "  texCoord:vsdk.toolkit.common.linealAlgebra.Vector2Dd@132",
        "  texCoord:vsdk.toolkit.common.linealAlgebra.Vector2Dd@136",
        "triangles:int[][]@140",
        "  triangle:int[][]@140",
        "    vertexIndices:int[]@140",
        "    texCoordIndices:int[]@146",
        "frames:Md2Frame[]@152",
        "  frame:Md2Frame@152",
        "    scale:vsdk.toolkit.common.linealAlgebra.Vector3Dd@152",
        "    translate:vsdk.toolkit.common.linealAlgebra.Vector3Dd@164",
        "    name:java.lang.String@176",
        "    vertices:vsdk.toolkit.common.linealAlgebra.Vector3Dd[]@192",
        "      vertex:vsdk.toolkit.common.linealAlgebra.Vector3Dd@192",
        "      vertex:vsdk.toolkit.common.linealAlgebra.Vector3Dd@196",
        "glCommands:Md2GlCommand[]@200",
        "  glCommand:Md2GlCommand@200",
        "  glCommand:Md2GlCommand@228",
        "  glCommand:Md2GlCommand@244"};
    ModelBytes model;
    LabelSink sink;
    Md2Mesh mesh;
    Md2Persistence persistence;
    int i;
    smallModel(1, &model);
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(model.data, model.length);
    MonitoredPersistenceElement source(bytes, &sink);

    // Action
    persistence.read(&source, NULL, &mesh);

    // Assert
    ASSERT_EQ(22L, sink.labels.size());
    for ( i = 0; i < 22; i++ ) {
        EXPECT_STREQ(expected[i], sink.labels.get(i).c_str());
    }
    source.close();
    delete bytes;
}

TEST(Md2PersistenceTest, given_smallModel_when_reading_then_decodesEachPart)
{
    // 1. Arrange
    static const float frameVertices[] = {11, 4, 126.5f, 10, 0, -1};
    static const float stripTexCoords[] = {0.25f, 0.5f, 0.75f, 1};
    ModelBytes model;
    Md2Mesh mesh;
    Md2Persistence persistence;
    int i;
    smallModel(1, &model);

    // Action
    BOOLEAN read = readModel(model, model.length, "", &mesh, &persistence);

    // Assert
    ASSERT_TRUE(read);
    ASSERT_EQ(1L, mesh.getSkinNames().size());
    EXPECT_STREQ("models/skin.pcx", mesh.getSkinNames().get(0).c_str());
    ASSERT_EQ(4L, mesh.getTexCoords().size());
    EXPECT_TRUE(mesh.getTexCoords().get(0) == -0.25f && mesh.getTexCoords().get(1) == 0.5f &&
                mesh.getTexCoords().get(2) == 1 && mesh.getTexCoords().get(3) == 2);
    ASSERT_EQ(2L, mesh.getTriangles().size());
    // 65535 keeps its 16 bits in the 16 bit int of Turbo C++
    EXPECT_TRUE(sameInts(mesh.getTriangles().get(0), 0, 1, (int)65535L));
    EXPECT_EQ(65535U, (unsigned int)mesh.getTriangles().get(0).get(2));
    EXPECT_TRUE(sameInts(mesh.getTriangles().get(1), 1, 0, 1));
    ASSERT_EQ(1L, mesh.getFrameNames().size());
    EXPECT_STREQ("stand01", mesh.getFrameNames().get(0).c_str());
    ASSERT_EQ(6L, mesh.getFrameVertices().get(0).size());
    for ( i = 0; i < 6; i++ ) {
        EXPECT_TRUE(mesh.getFrameVertices().get(0).get(i) == frameVertices[i]);
    }
    ASSERT_EQ(2L, mesh.getFrameNormalIndices().get(0).size());
    EXPECT_EQ(7, mesh.getFrameNormalIndices().get(0).get(0));
    EXPECT_EQ(161, mesh.getFrameNormalIndices().get(0).get(1));
    ASSERT_EQ(4L, mesh.getGlCmdTexCoordsStrip().get(0).size());
    for ( i = 0; i < 4; i++ ) {
        EXPECT_TRUE(mesh.getGlCmdTexCoordsStrip().get(0).get(i) == stripTexCoords[i]);
    }
    ASSERT_EQ(2L, mesh.getGlCmdVertIndexStrip().get(0).size());
    EXPECT_EQ(0, mesh.getGlCmdVertIndexStrip().get(0).get(0));
    EXPECT_EQ(1, mesh.getGlCmdVertIndexStrip().get(0).get(1));
    ASSERT_EQ(1L, mesh.getGlCmdVertIndexFan().get(0).size());
    EXPECT_EQ(1, mesh.getGlCmdVertIndexFan().get(0).get(0));
    ASSERT_EQ(1L, mesh.getSkins().size());
    EXPECT_TRUE(mesh.getSkins().get(0) == NULL);
}

TEST(Md2PersistenceTest, given_modelWithoutSkins_when_readingAMissingTexture_then_usesATestPattern)
{
    // 1. Arrange
    ModelBytes model;
    Md2Mesh mesh;
    Md2Persistence persistence;
    smallModel(0, &model);

    // Action
    BOOLEAN read = readModel(model, model.length, MD2_FOLDER "missing.dds", &mesh, &persistence);

    // Assert
    ASSERT_TRUE(read);
    EXPECT_EQ(0L, mesh.getSkinNames().size());
    ASSERT_EQ(1L, mesh.getSkins().size());
    ASSERT_TRUE(mesh.getSkins().get(0) != NULL);
    EXPECT_EQ(64, mesh.getSkins().get(0)->getXSize());
    delete mesh.getSkins().get(0);
}

TEST(Md2PersistenceTest, given_otherFiles_when_reading_then_answersFalse)
{
    // 1. Arrange
    const String path = vitralTestTempDir() + "md2other.md2";
    ModelBytes otherIdent;
    ModelBytes otherVersion;
    const ModelBytes *models[2];
    Md2Persistence persistence;
    int i;
    smallModel(1, &otherIdent);
    otherIdent.data[0] = 'X';
    smallModel(1, &otherVersion);
    otherVersion.data[4] = 7;
    models[0] = &otherIdent;
    models[1] = &otherVersion;

    for ( i = 0; i < 2; i++ ) {
        Md2Mesh mesh;
        ASSERT_TRUE(writeFile(path, models[i]->data, models[i]->length));

        // Action
        BOOLEAN read = persistence.read(path.c_str(), "", &mesh, 2.0);
        remove(path.c_str());

        // Assert
        EXPECT_FALSE(read);
        EXPECT_EQ(PERSISTENCE_OK, persistence.getStatus());
    }
}

TEST(Md2PersistenceTest, given_truncatedOrMissingFile_when_reading_then_fails)
{
    // 1. Arrange
    ModelBytes model;
    Md2Mesh truncatedMesh;
    Md2Mesh missingMesh;
    Md2Persistence truncated;
    Md2Persistence missing;
    smallModel(1, &model);

    // Action
    BOOLEAN truncatedRead = readModel(model, model.length - 6, "", &truncatedMesh, &truncated);
    BOOLEAN missingRead = missing.read(MD2_FOLDER "missing.md2", "", &missingMesh);

    // Assert
    EXPECT_FALSE(truncatedRead);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, truncated.getStatus());
    EXPECT_TRUE(truncated.getProblem().contains(String("ends before its data")));
    EXPECT_FALSE(missingRead);
    EXPECT_EQ(PERSISTENCE_IO_ERROR, missing.getStatus());
}

TEST(Md2PersistenceTest, given_aFanThenAStrip_when_read_then_theOrderOfTheCommandsIsKept)
{
    // 1. Arrange
    ModelBytes model;
    Md2Mesh mesh;
    Md2Persistence persistence;
    fanThenStripModel(&model);
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(model.data, model.length);

    // Action
    BOOLEAN read = persistence.read(bytes, NULL, &mesh);
    delete bytes;

    // Assert
    EXPECT_TRUE(read);
    ASSERT_EQ(2L, mesh.getGlCmdIsStrip().size());
    EXPECT_FALSE(mesh.getGlCmdIsStrip().get(0));
    EXPECT_TRUE(mesh.getGlCmdIsStrip().get(1));
    EXPECT_EQ(1L, mesh.getGlCmdVertIndexFan().size());
    ASSERT_EQ(1L, mesh.getGlCmdVertIndexStrip().size());
    EXPECT_TRUE(sameInts(mesh.getGlCmdVertIndexStrip().get(0), 0, 1, 2));
}

VITRAL_TEST_MAIN()
