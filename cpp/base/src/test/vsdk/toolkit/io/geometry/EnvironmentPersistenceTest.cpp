#include <cstdio>
#include <string>
#include <unistd.h>
#include <gtest/gtest.h>
#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.java`.
The C++ port reads OBJ, PLY, 3DS and VRML scenes, but no ASE nor
compressed ones: the tests of those formats are not ported, and their
files are left unread as the ones of an unknown extension.
*/
namespace {

const char* const VRML_TRIANGLE =
    "#VRML V2.0 utf8\n"
    "Shape { geometry IndexedFaceSet {\n"
    "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n"
    "  coordIndex [ 0 1 2 -1 ]\n"
    "} }\n";

} // namespace

TEST(EnvironmentPersistenceTest, given_plyFile_when_importing_then_readsItsMesh)
{
    // 1. Arrange
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/mug.ply");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(
        scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(mesh->getNumTriangles(), 3450);
}

TEST(EnvironmentPersistenceTest, given_fileOfAnUnknownExtension_when_importing_then_leavesTheSceneEmpty)
{
    // 1. Arrange
    std::string path = ::testing::TempDir() + "environment_" +
        std::to_string(::getpid()) + "_triangle.txt";
    FILE* out = std::fopen(path.c_str(), "w");
    ASSERT_NE(out, nullptr);
    std::fputs(VRML_TRIANGLE, out);
    std::fclose(out);
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(java::File(path.c_str()), &scene);
    std::remove(path.c_str());

    // Assert
    EXPECT_EQ(scene.getSimpleBodies().size(), 0);
}

TEST(EnvironmentPersistenceTest, given_vrmlFiles_when_importing_then_readsThemWhateverTheCaseOfTheExtension)
{
    const char* const names[] = { "triangle.wrl", "triangle.WRL" };
    for ( int i = 0; i < 2; i++ ) {
        // 1. Arrange
        std::string path = ::testing::TempDir() + "environment_" +
            std::to_string(::getpid()) + "_" + names[i];
        FILE* out = std::fopen(path.c_str(), "w");
        ASSERT_NE(out, nullptr);
        std::fputs(VRML_TRIANGLE, out);
        std::fclose(out);
        SimpleScene scene;

        // Action
        EnvironmentPersistence::importEnvironment(java::File(path.c_str()), &scene);
        std::remove(path.c_str());

        // Assert
        ASSERT_EQ(scene.getSimpleBodies().size(), 1) << names[i];
        TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(
            scene.getSimpleBodies().get(0)->getGeometry());
        ASSERT_NE(mesh, nullptr) << names[i];
        EXPECT_EQ(mesh->getNumTriangles(), 1) << names[i];
    }
}

TEST(EnvironmentPersistenceTest, given_vrmlFileWithAnImageTexture_when_importing_then_readsTheImageBesideIt)
{
    // 1. Arrange: etc/vrml/earth.wrl names ../textures/miniearth.png
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/vrml/earth.wrl");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    EXPECT_NE(dynamic_cast<Sphere*>(scene.getSimpleBodies().get(0)->getGeometry()), nullptr);
#ifdef VITRAL_WITH_PNG
    Image* texture = scene.getSimpleBodies().get(0)->getTexture();
    ASSERT_NE(texture, nullptr);
    EXPECT_GT(texture->getXSize(), 0);
    EXPECT_GT(texture->getYSize(), 0);
#endif
}

#ifdef VITRAL_WITH_JPEG
TEST(EnvironmentPersistenceTest, given_vrmlFileWithAPanorama_when_importing_then_makesACubemapOfTheJpegImages)
{
    // 1. Arrange: etc/vrml/lightsAndBackground.wrl names the six faces of ../cubemaps/dorise1
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/vrml/lightsAndBackground.wrl");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    CubemapBackground* cubemap = dynamic_cast<CubemapBackground*>(scene.getActiveBackground());
    ASSERT_NE(cubemap, nullptr);
    for ( int i = 0; i < 6; i++ ) {
        ASSERT_NE(cubemap->getImages()[i], nullptr);
        EXPECT_GT(cubemap->getImages()[i]->getXSize(), 0);
    }
}
#endif
