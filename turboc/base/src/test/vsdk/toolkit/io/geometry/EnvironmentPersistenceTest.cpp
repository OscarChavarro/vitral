#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <stdio.h>

#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"

/*
Turbo C++ port of
java/base/src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.java.
The port reads OBJ, PLY, 3DS and VRML scenes (VRML also compressed with
gzip, when built with zlib), but no ASE: its tests are not ported, and its
files are left unread as the ones of an unknown extension. Where Java and
the C++ port throw, the port gives the problem through its `problem`
argument.
*/

static const char* const VRML_TRIANGLE =
    "#VRML V2.0 utf8\n"
    "Shape { geometry IndexedFaceSet {\n"
    "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n"
    "  coordIndex [ 0 1 2 -1 ]\n"
    "} }\n";

TEST(EnvironmentPersistenceTest, given_plyFile_when_importing_then_readsItsMesh)
{
    // 1. Arrange
    File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/mug.ply");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    Geometry* geometry = scene.getSimpleBodies().get(0)->getGeometry();
    ASSERT_TRUE(geometry->instanceOf(TriangleMesh::CLASS));
    EXPECT_EQ(((TriangleMesh*)geometry)->getNumTriangles(), 3450);
}

TEST(EnvironmentPersistenceTest, given_fileOfAnUnknownExtension_when_importing_then_leavesTheSceneEmpty)
{
    // 1. Arrange
    StringBuilder name;
    name.append("/tmp/en").append((long)(System::nanoTime() % 1000000)).append(".txt");
    String path = name.toString();
    FILE* out = fopen(File::toPlatformName(path).c_str(), "w");
    ASSERT_TRUE(out != 0);
    fputs(VRML_TRIANGLE, out);
    fclose(out);
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(File(path), &scene);
    remove(File::toPlatformName(path).c_str());

    // Assert
    EXPECT_EQ(scene.getSimpleBodies().size(), 0);
}

/// A name for a temporary file of the tests (8.3 on DOS), with the given extension
static String
temporaryName(const char* extension)
{
    StringBuilder name;
    name.append(vitralTestTempDir()).append("en")
        .append((long)(System::nanoTime() % 1000000)).append(extension);
    return name.toString();
}

TEST(EnvironmentPersistenceTest, given_vrmlFiles_when_importing_then_readsThemWhateverTheCaseOfTheExtension)
{
    const char* const extensions[] = { ".wrl", ".WRL" };
    int i;
    for ( i = 0; i < 2; i++ ) {
        // 1. Arrange
        String path = temporaryName(extensions[i]);
        FILE* out = fopen(File::toPlatformName(path).c_str(), "w");
        ASSERT_TRUE(out != 0);
        fputs(VRML_TRIANGLE, out);
        fclose(out);
        SimpleScene scene;

        // Action
        EnvironmentPersistence::importEnvironment(File(path), &scene);
        remove(File::toPlatformName(path).c_str());

        // Assert
        ASSERT_EQ(scene.getSimpleBodies().size(), 1);
        Geometry* geometry = scene.getSimpleBodies().get(0)->getGeometry();
        ASSERT_TRUE(geometry->instanceOf(TriangleMesh::CLASS));
        EXPECT_EQ(((TriangleMesh*)geometry)->getNumTriangles(), 1);
    }
}

TEST(EnvironmentPersistenceTest, given_vrmlFileWithAnImageTexture_when_importing_then_readsTheImageBesideIt)
{
    // 1. Arrange: etc/geometry/vrml/earth.wrl names ../../textures/miniearth.png
    File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    EXPECT_TRUE(scene.getSimpleBodies().get(0)->getGeometry()->instanceOf(Sphere::CLASS));
#ifdef VITRAL_WITH_PNG
    Image* texture = scene.getSimpleBodies().get(0)->getTexture();
    ASSERT_TRUE(texture != NULL);
    EXPECT_GT(texture->getXSize(), 0);
    EXPECT_GT(texture->getYSize(), 0);
#endif
}

#ifdef VITRAL_WITH_JPEG
TEST(EnvironmentPersistenceTest, given_vrmlFileWithAPanorama_when_importing_then_makesACubemapOfTheJpegImages)
{
    // 1. Arrange: etc/geometry/vrml/lightsAndBackground.wrl names the six faces of ../../cubemaps/dorise1
    File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/lightsAndBackground.wrl");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    Background* background = scene.getActiveBackground();
    ASSERT_TRUE(background != NULL && background->instanceOf(CubemapBackground::CLASS));
    CubemapBackground* cubemap = (CubemapBackground*)background;
    int i;
    for ( i = 0; i < 6; i++ ) {
        ASSERT_TRUE(cubemap->getImages()[i] != NULL);
        EXPECT_GT(cubemap->getImages()[i]->getXSize(), 0);
    }
}
#endif

TEST(EnvironmentPersistenceTest, given_vrmlFileWithAnError_when_importing_then_givesItsLineAndLeavesTheSceneAsItWas)
{
    // 1. Arrange: a scene with one body; errors/unknownNode.wrl has an error on line 3
    SimpleScene scene;
    EnvironmentPersistence::importEnvironment(File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earthPixel.wrl"), &scene);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    ArrayList<String> messages;
    String problem;

    // Action
    EnvironmentPersistence::importEnvironment(
        File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/errors/unknownNode.wrl"), &scene, &messages, &problem);

    // Assert
    EXPECT_GE(problem.indexOf("line 3: error: unknown node type Teapot"), 0);
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
}

TEST(EnvironmentPersistenceTest, given_vrmlFileWithWarnings_when_importingWithMessages_then_givesThemWithTheirLines)
{
    // 1. Arrange: grouping.wrl inlines doesNotExist.wrl on line 80
    SimpleScene scene;
    ArrayList<String> messages;
    String problem;

    // Action
    EnvironmentPersistence::importEnvironment(
        File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/grouping.wrl"), &scene, &messages, &problem);

    // Assert
    EXPECT_TRUE(problem.isEmpty());
    ASSERT_GT(messages.size(), 0);
    BOOLEAN missingInline = FALSE;
    long i;
    for ( i = 0; i < messages.size(); i++ ) {
        EXPECT_TRUE(messages.get(i).startsWith("grouping.wrl: line "));
        missingInline = missingInline || messages.get(i).indexOf("line 80: warning:") >= 0;
    }
    EXPECT_TRUE(missingInline);
    EXPECT_GT(scene.getSimpleBodies().size(), 0);
}

#ifdef VITRAL_WITH_ZLIB
TEST(EnvironmentPersistenceTest, given_gzipCompressedVrmlFile_when_importing_then_readsTheSameSceneAsThePlainOne)
{
    // 1. Arrange
    SimpleScene plain;
    SimpleScene compressed;
    ArrayList<String> plainMessages;
    ArrayList<String> compressedMessages;
    String problem;

    // Action
    EnvironmentPersistence::importEnvironment(
        File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl"), &plain, &plainMessages, &problem);
    EnvironmentPersistence::importEnvironment(
        File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl.gz"), &compressed, &compressedMessages, &problem);

    // Assert
    ASSERT_EQ(compressed.getSimpleBodies().size(), 1);
    Geometry* geometry = compressed.getSimpleBodies().get(0)->getGeometry();
    ASSERT_TRUE(geometry->instanceOf(Sphere::CLASS));
    EXPECT_EQ(((Sphere*)geometry)->getRadius(), 6.371);
    EXPECT_EQ(compressed.getCameras().size(), plain.getCameras().size());
    EXPECT_EQ(compressed.getLights().size(), plain.getLights().size());
    EXPECT_EQ(compressedMessages.size(), plainMessages.size());
#ifdef VITRAL_WITH_PNG
    EXPECT_TRUE(compressed.getSimpleBodies().get(0)->getTexture() != NULL);
#endif
}

TEST(EnvironmentPersistenceTest, given_truncatedGzipVrmlFile_when_importing_then_givesTheProblemAndLeavesTheSceneAsItWas)
{
    // 1. Arrange: the first half of earth.wrl.gz
    ArrayList<char> bytes;
    FILE* in = fopen(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl.gz", "rb");
    ASSERT_TRUE(in != NULL);
    int c;
    while ( (c = fgetc(in)) != EOF ) {
        bytes.add((char)c);
    }
    fclose(in);
    String path = temporaryName(".wrz");
    FILE* out = fopen(File::toPlatformName(path).c_str(), "wb");
    ASSERT_TRUE(out != NULL);
    long i;
    for ( i = 0; i < bytes.size() / 2; i++ ) {
        fputc(bytes.get(i), out);
    }
    fclose(out);
    SimpleScene scene;
    String problem;

    // Action
    EnvironmentPersistence::importEnvironment(File(path), &scene, NULL, &problem);
    remove(File::toPlatformName(path).c_str());

    // Assert
    EXPECT_GE(problem.indexOf("gzip"), 0);
    EXPECT_EQ(scene.getSimpleBodies().size(), 0);
}
#endif

VITRAL_TEST_MAIN()
