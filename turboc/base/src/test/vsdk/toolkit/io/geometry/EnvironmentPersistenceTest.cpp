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
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"

/*
Turbo C++ port of
java/base/src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.java.
The port reads only OBJ and PLY scenes: it has no ASE nor VRML readers, so
the tests of those formats are not ported, and their files are left unread
as the ones of an unknown extension.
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

VITRAL_TEST_MAIN()
