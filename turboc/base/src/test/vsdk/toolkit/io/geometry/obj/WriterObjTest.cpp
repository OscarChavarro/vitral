#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/geometry/obj/WriterObj.h"

// A triangle at the height z: (0, 0, z), (1, 0, z) and (0, 1, z), with the
// texture coordinates (0, 0), (1, 0) and (0, 1) and the normal (0, 0, 1)
// when asked for.
static TriangleMesh* triangle(double z, BOOLEAN withUvs, BOOLEAN withNormals)
{
    TriangleMesh* mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(3);
    ArrayList<double>& positions = mesh->getVertexPositions();
    positions.set(3, 1);
    positions.set(7, 1);
    positions.set(2, z);
    positions.set(5, z);
    positions.set(8, z);
    if ( withUvs ) {
        mesh->initVertexUvsArray();
        mesh->getVertexUvs().set(2, 1);
        mesh->getVertexUvs().set(5, 1);
    }
    if ( withNormals ) {
        mesh->initVertexNormalsArray();
        ArrayList<double>& normals = mesh->getVertexNormals();
        normals.set(2, 1);
        normals.set(5, 1);
        normals.set(8, 1);
    }
    mesh->initTriangleArrays(1);
    mesh->getTriangleIndexes().set(1, 1);
    mesh->getTriangleIndexes().set(2, 2);
    return mesh;
}

// Adds to the scene, which owns it, a body for the geometry.
static void addBody(SimpleScene& scene, Geometry* geometry)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    scene.getSimpleBodies().add(body);
}

static String write(SimpleScene& scene)
{
    ByteArrayOutputStream out;
    WriterObj::exportEnvironment(out, &scene);
    StringBuilder text;
    int i;
    for ( i = 0; i < out.size(); i++ ) {
        text.append((char)out.toByteArray()[i]);
    }
    return text.toString();
}

// The lines of the faces of the text, each ended by a new line.
static String faces(const String& text)
{
    String result;
    int start = 0;
    while ( start < (int)text.length() ) {
        int end = text.indexOf('\n', start);
        if ( end < 0 ) {
            end = (int)text.length();
        }
        String line = text.substring(start, end);
        if ( line.startsWith("f ") ) {
            result += line;
            result += "\n";
        }
        start = end + 1;
    }
    return result;
}

// True when the corner of the triangles of both meshes is at the same place.
static BOOLEAN sameCorner(TriangleMesh& a, TriangleMesh& b, int corner)
{
    int va = a.getTriangleIndexes().get(corner);
    int vb = b.getTriangleIndexes().get(corner);
    int k;
    for ( k = 0; k < 3; k++ ) {
        if ( fabs(a.getVertexPositions().get(3 * va + k) -
                  b.getVertexPositions().get(3 * vb + k)) > 1e-12 ) {
            return FALSE;
        }
    }
    return TRUE;
}

TEST(WriterObjTest, given_meshWithUvsAndNormals_when_writing_then_writesItYUp)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(scene, triangle(2, TRUE, TRUE));

    // Action
    String text = write(scene);

    // Assert
    EXPECT_TRUE(text.equals(
        "# OBJ File generated with VitralSDK.\n"
        "# http://sophia.javeriana.edu.co/~ochavarr\n"
        "# 3 vertex positions\n"
        "v 0.0 2.0 0.0\n"
        "v 1.0 2.0 0.0\n"
        "v 0.0 2.0 -1.0\n"
        "# 3 vertex texture coordinates\n"
        "vt 0.0 0.0\n"
        "vt 1.0 0.0\n"
        "vt 0.0 1.0\n"
        "# 3 vertex normals\n"
        "vn 0.0 1.0 0.0\n"
        "vn 0.0 1.0 0.0\n"
        "vn 0.0 1.0 0.0\n"
        "# 1 triangles\n"
        "o NewObject\n"
        "f 1/1/1 2/2/2 3/3/3\n"));
}

TEST(WriterObjTest, given_threeMeshes_when_writing_then_numbersTheVerticesOfEachAfterTheOthers)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(scene, triangle(0, FALSE, FALSE));
    addBody(scene, triangle(1, FALSE, FALSE));
    addBody(scene, triangle(2, FALSE, FALSE));

    // Action
    String text = write(scene);

    // Assert
    EXPECT_TRUE(faces(text).equals("f 1 2 3\nf 4 5 6\nf 7 8 9\n"));
}

TEST(WriterObjTest, given_meshesWithOnlyUvsOrOnlyNormals_when_writing_then_cornersReferToWhatTheyHave)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(scene, triangle(0, TRUE, FALSE));
    addBody(scene, triangle(1, FALSE, TRUE));

    // Action
    String text = write(scene);

    // Assert
    EXPECT_TRUE(faces(text).equals("f 1/1 2/2 3/3\nf 4//4 5//5 6//6\n"));
}

TEST(WriterObjTest, given_sceneOfSeveralGeometries_when_readingTheFileBack_then_hasItsMeshes)
{
    // 1. Arrange
    TriangleMesh* mesh = triangle(2, TRUE, TRUE);
    FunctionalExplicitSurface* surface = new FunctionalExplicitSurface("x*y");
    SimpleScene scene;
    addBody(scene, mesh);
    addBody(scene, new Sphere(1));
    addBody(scene, surface);
    StringBuilder name;
    name.append("/tmp/wo").append((long)(System::nanoTime() % 1000000)).append(".obj");
    String path = name.toString();
    {
        FileOutputStream out(File::toPlatformName(path).c_str());
        EnvironmentPersistence::exportEnvironmentObj(out, &scene);
        out.close();
    }
    SimpleScene back;

    // Action
    EnvironmentPersistence::importEnvironment(File(path), &back);
    remove(File::toPlatformName(path).c_str());

    // Assert
    ASSERT_EQ(back.getSimpleBodies().size(), 1);
    ArrayList<TriangleMesh>& meshes =
        ((TriangleMeshGroup*)back.getSimpleBodies().get(0)->getGeometry())->getMeshes();
    TriangleMesh* originals[2];
    originals[0] = mesh;
    originals[1] = surface->getInternalTriangleMesh();
    ASSERT_EQ(meshes.size(), 2);
    int i;
    for ( i = 0; i < 2; i++ ) {
        ASSERT_EQ(meshes.get(i).getNumTriangles(), originals[i]->getNumTriangles());
        int corner;
        for ( corner = 0; corner < 3 * originals[i]->getNumTriangles(); corner++ ) {
            EXPECT_TRUE(sameCorner(meshes.get(i), *originals[i], corner));
        }
    }
}

VITRAL_TEST_MAIN()
