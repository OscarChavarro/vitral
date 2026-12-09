#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/obj/ReaderObj.h"

// C++ port note: where Java throws, the turboc reader adds no body and gives
// the problem, so the broken files are checked through the problem text.

// A new folder in /tmp for the files of a test, removed with them.
class ObjFolder {
  private:
    String path;
    ArrayList<String> files;

  public:
    ObjFolder()
    {
        StringBuilder name;
        name.append("/tmp/ro").append((long)(System::nanoTime() % 1000000)).append("/");
        path = name.toString();
        File(path).mkdirs();
    }

    ~ObjFolder()
    {
        long int i;
        for ( i = 0; i < files.size(); i++ ) {
            remove(File::toPlatformName(files.get(i)).c_str());
        }
        remove(File::toPlatformName(path).c_str());
    }

    // Writes the bytes as a file of the folder.
    String writeBytes(const char* name, const char* bytes, int length)
    {
        String file = path + name;
        FILE* out = fopen(File::toPlatformName(file).c_str(), "wb");
        if ( out != 0 ) {
            fwrite(bytes, 1, (size_t)length, out);
            fclose(out);
        }
        files.add(file);
        return file;
    }

    // Writes the lines as a file of the folder.
    String write(const char* name, const char* const* lines, int count)
    {
        String text;
        int i;
        for ( i = 0; i < count; i++ ) {
            text += lines[i];
            text += "\n";
        }
        return writeBytes(name, text.c_str(), (int)text.length());
    }
};

#define WRITE(folder, name, lines) (folder).write((name), (lines), (int)(sizeof(lines) / sizeof((lines)[0])))

static SimpleBody* read(SimpleScene* scene, const String& path, String* problem)
{
    scene->getSimpleBodies().clear();
    ReaderObj::importEnvironment(File(path), scene, problem);
    if ( scene->getSimpleBodies().size() != 1 ) {
        return 0;
    }
    return scene->getSimpleBodies().get(0);
}

static ArrayList<TriangleMesh>* meshes(SimpleScene* scene, const String& path)
{
    String problem;
    SimpleBody* body = read(scene, path, &problem);
    if ( body == 0 ) {
        return 0;
    }
    return &((TriangleMeshGroup*)body->getGeometry())->getMeshes();
}

// The corner of a triangle as the file has it: (x, -z, y) is (x, y, z).
static BOOLEAN hasPosition(TriangleMesh& mesh, int triangle, int corner, double x, double y,
                           double z)
{
    int vertex = mesh.getTriangleIndexes().get(3 * triangle + corner);
    ArrayList<double>& p = mesh.getVertexPositions();
    return fabs(p.get(3 * vertex) - x) < 1e-12 && fabs(p.get(3 * vertex + 2) - y) < 1e-12 &&
           fabs(-p.get(3 * vertex + 1) - z) < 1e-12;
}

static BOOLEAN hasUv(TriangleMesh& mesh, int triangle, int corner, double u, double v)
{
    int vertex = mesh.getTriangleIndexes().get(3 * triangle + corner);
    return mesh.getVertexUvs().get(2 * vertex) == u && mesh.getVertexUvs().get(2 * vertex + 1) == v;
}

static BOOLEAN hasNormal(TriangleMesh& mesh, int triangle, int corner, double x, double y,
                         double z)
{
    int vertex = mesh.getTriangleIndexes().get(3 * triangle + corner);
    ArrayList<double>& n = mesh.getVertexNormals();
    return fabs(n.get(3 * vertex) - x) < 1e-12 && fabs(n.get(3 * vertex + 2) - y) < 1e-12 &&
           fabs(-n.get(3 * vertex + 1) - z) < 1e-12;
}

static BOOLEAN hasRanges(ArrayList< ArrayList<int> >& table, const int* expected, int count)
{
    long int i;
    if ( table.size() != count ) {
        return FALSE;
    }
    for ( i = 0; i < count; i++ ) {
        if ( table.get(i).get(0) != expected[2 * i] ||
             table.get(i).get(1) != expected[2 * i + 1] ) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOLEAN hasMaterialNames(TriangleMesh& mesh, const char* const* names, int count)
{
    long int i;
    if ( mesh.getMaterials().size() != count ) {
        return FALSE;
    }
    for ( i = 0; i < count; i++ ) {
        if ( !mesh.getMaterials().get(i)->getName().equals(names[i]) ) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOLEAN same(const ColorRgb& color, double r, double g, double b)
{
    return color.r() == r && color.g() == g && color.b() == b;
}

TEST(ReaderObjTest, given_sampleFile_when_reading_then_hasAMeshForEachGroup)
{
    // 1. Arrange
    String file(VITRAL_REPOSITORY_ROOT "/etc/geometry/trivial.obj");
    SimpleScene scene;
    String problem;

    // Action
    SimpleBody* body = read(&scene, file, &problem);

    // Assert
    ASSERT_TRUE(body != 0);
    EXPECT_TRUE(same(body->getMaterial()->getDiffuse(), 0.5, 0.9, 0.5));
    ArrayList<TriangleMesh>& list = ((TriangleMeshGroup*)body->getGeometry())->getMeshes();
    ASSERT_EQ(list.size(), 2);
    EXPECT_TRUE(list.get(0).getName().equals("group1"));
    EXPECT_TRUE(list.get(1).getName().equals("group2"));
    TriangleMesh& first = list.get(0);
    EXPECT_EQ(first.getNumTriangles(), 3);
    const char* names[] = {"testRed", "testGreen", "testBlue"};
    EXPECT_TRUE(hasMaterialNames(first, names, 3));
    const int materialRanges[] = {0, 0, 1, 0, 2, 1, 3, 2};
    EXPECT_TRUE(hasRanges(first.getMaterialRanges(), materialRanges, 4));
    EXPECT_EQ(list.get(1).getNumTriangles(), 5);
    // Which textures are read depends on the image formats of the port
    ArrayList< ArrayList<int> >& textureRanges = list.get(1).getTextureRanges();
    ASSERT_EQ(textureRanges.size(), 4);
    long int i;
    for ( i = 0; i < textureRanges.size(); i++ ) {
        EXPECT_EQ(textureRanges.get(i).get(0), 0);
    }
}

TEST(ReaderObjTest, given_eachFormOfCorner_when_reading_then_findsItsIndexes)
{
    // 1. Arrange
    ObjFolder folder;
    const char* lines[] = {"v 0 0 0", "v 1 0 0", "v 1 1 0", "v\t0 1 0", "vt 0.25 0.5 w",
        "vt 0.75 1 9", "vn 0 0 1", "vn 0 1 0", "f 1 2 3", "f -4 -2 -1", "f 1/1 2/2 3/1",
        "f 1//2 3//1 4//2", "f 2/2/1 3/1/2 4/x/1", "f 1/1/1 2/2/1", "f 9 1 2"};
    String file = WRITE(folder, "corners.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    TriangleMesh& mesh = list->get(0);
    EXPECT_EQ(mesh.getNumTriangles(), 6);
    EXPECT_TRUE(hasPosition(mesh, 1, 2, 0, 1, 0));
    EXPECT_TRUE(hasUv(mesh, 0, 0, 0, 0));
    EXPECT_TRUE(hasNormal(mesh, 0, 0, 0, 0, 0));
    EXPECT_TRUE(hasUv(mesh, 2, 1, 0.75, 1));
    EXPECT_TRUE(hasNormal(mesh, 2, 1, 0, 0, 0));
    EXPECT_TRUE(hasUv(mesh, 3, 1, 0, 0));
    EXPECT_TRUE(hasNormal(mesh, 3, 0, 0, 1, 0));
    EXPECT_TRUE(hasUv(mesh, 4, 0, 0.75, 1));
    EXPECT_TRUE(hasNormal(mesh, 4, 0, 0, 0, 1));
    EXPECT_TRUE(hasUv(mesh, 4, 2, 0, 0));
    EXPECT_TRUE(hasPosition(mesh, 5, 0, 0, 0, 0));
}

TEST(ReaderObjTest, given_repeatedCorners_when_reading_then_sharesTheirVertexes)
{
    // 1. Arrange
    ObjFolder folder;
    const char* lines[] = {"v 0 0 0", "v 1 0 0", "v 1 1 0", "v 0 1 0", "vn 0 0 1",
        "f 1//1 2//1 3//1 4//1", "f 1 2 3"};
    String file = WRITE(folder, "square.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    TriangleMesh& mesh = list->get(0);
    EXPECT_EQ(mesh.getNumTriangles(), 3);
    EXPECT_EQ(mesh.getNumVertices(), 7);
    const int expected[] = {0, 1, 2, 0, 2, 3, 4, 5, 6};
    ASSERT_EQ(mesh.getTriangleIndexes().size(), 9);
    int i;
    for ( i = 0; i < 9; i++ ) {
        EXPECT_EQ(mesh.getTriangleIndexes().get(i), expected[i]);
    }
}

TEST(ReaderObjTest, given_objects_when_reading_then_sharesThePositionsAndSkipsEmptyOnes)
{
    // 1. Arrange
    ObjFolder folder;
    const char* lines[] = {"# objects", "g named", "o first", "v 0 0 0", "v 1 0 0", "v 0 1 0",
        "f 1 2 3", "g", "s 1", "o empty", "o last", "v 0 0 1", "f 1 2 4"};
    String file = WRITE(folder, "objects.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    ASSERT_EQ(list->size(), 2);
    EXPECT_TRUE(list->get(0).getName().equals("first"));
    EXPECT_TRUE(list->get(1).getName().equals("last"));
    EXPECT_TRUE(hasPosition(list->get(1), 0, 2, 0, 0, 1));
    const char* names[] = {"default obj material"};
    EXPECT_TRUE(hasMaterialNames(list->get(0), names, 1));
    const int ranges[] = {0, 0};
    EXPECT_TRUE(hasRanges(list->get(0).getMaterialRanges(), ranges, 1));
}

TEST(ReaderObjTest, given_fileWithoutPositions_when_reading_then_hasNoMeshes)
{
    // 1. Arrange
    ObjFolder folder;
    const char* lines[] = {"g nothing", "usemtl none"};
    String file = WRITE(folder, "empty.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    EXPECT_EQ(list->size(), 0);
}

TEST(ReaderObjTest, given_materialLibrary_when_reading_then_usesItsMaterials)
{
    // 1. Arrange
    ObjFolder folder;
    const char* library[] = {"Kd 0.1 0.2 0.3", "newmtl red", "Kd 1 0 0", "Ka 0.1 0.1 0.1",
        "Ks 0.5 0.5 0.5", "Ns 20", "d 0.5", "newmtl blue", "Ke 0.2 0.2 0.2", "Tf 0.3 0.3 0.3",
        "Ni 1.5", "Tr 0.25", "illum 2", "map_Kd none.png", "newmtl teal", "Kt 0 0.5 0.5"};
    WRITE(folder, "lib.mtl", library);
    const char* lines[] = {"mtllib lib.mtl", "v 0 0 0", "v 1 0 0", "v 0 1 0", "usemtl red",
        "f 1 2 3", "usemtl missing", "f 1 2 3", "usemtl blue", "f 1 2 3", "usemtl teal",
        "g second", "f 3 2 1"};
    String file = WRITE(folder, "material.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    ArrayList<SimpleMaterial*>& materials = list->get(0).getMaterials();
    const char* names[] = {"red", "VSDK_default_material", "blue", "teal"};
    EXPECT_TRUE(hasMaterialNames(list->get(0), names, 4));
    SimpleMaterial* red = materials.get(0);
    EXPECT_TRUE(same(red->getDiffuse(), 1, 0, 0));
    EXPECT_NEAR(red->getAmbient().r(), 0.1, 1e-7);
    EXPECT_TRUE(same(red->getSpecular(), 0.5, 0.5, 0.5));
    EXPECT_EQ(red->getPhongExponent(), 20.0);
    EXPECT_EQ(red->getOpacity(), 0.5);
    EXPECT_FALSE(red->isDoubleSided());
    SimpleMaterial* blue = materials.get(2);
    EXPECT_NEAR(blue->getEmission().r(), 0.2, 1e-7);
    EXPECT_NEAR(blue->getTransmittance().g(), 0.3, 1e-7);
    EXPECT_EQ(blue->getIndexOfRefraction(), 1.5);
    EXPECT_EQ(blue->getOpacity(), 0.75);
    EXPECT_EQ(materials.get(3)->getTransmittance().b(), 0.5);
    const int ranges[] = {0, 0, 1, 0, 2, 1, 3, 2, 3, 3};
    EXPECT_TRUE(hasRanges(list->get(0).getMaterialRanges(), ranges, 5));
    SimpleMaterial* first = list->get(1).getMaterials().get(0);
    EXPECT_TRUE(first->getName().equals("default"));
    EXPECT_NEAR(first->getDiffuse().b(), 0.3, 1e-7);
}

TEST(ReaderObjTest, given_missingLibrary_when_reading_then_usesDefaultMaterials)
{
    // 1. Arrange
    ObjFolder folder;
    const char* lines[] = {"mtllib absent.mtl", "usemtl red", "v 0 0 0", "v 1 0 0", "v 0 1 0",
        "f 1 2 3"};
    String file = WRITE(folder, "nolib.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    const char* names[] = {"VSDK_default_material"};
    EXPECT_TRUE(hasMaterialNames(list->get(0), names, 1));
}

TEST(ReaderObjTest, given_libraryWithoutDefaultLines_when_readingWithoutUsemtl_then_usesItsFirstNamedMaterial)
{
    // 1. Arrange
    ObjFolder folder;
    const char* library[] = {"# only named materials", "newmtl gray", "Kd 0.8 0.8 0.8",
        "newmtl red", "Kd 1 0 0"};
    WRITE(folder, "named.mtl", library);
    const char* lines[] = {"mtllib named.mtl", "v 0 0 0", "v 1 0 0", "v 0 1 0", "f 1 2 3"};
    String file = WRITE(folder, "nousemtl.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    const char* names[] = {"gray"};
    EXPECT_TRUE(hasMaterialNames(list->get(0), names, 1));
    EXPECT_NEAR(list->get(0).getMaterials().get(0)->getDiffuse().r(), 0.8, 1e-7);
}

TEST(ReaderObjTest, given_textures_when_reading_then_readsEachFileOnce)
{
    // 1. Arrange
    ObjFolder folder;
    FILE* earth = fopen(File::toPlatformName(VITRAL_REPOSITORY_ROOT "/etc/textures/miniearth.png")
                            .c_str(), "rb");
    ASSERT_TRUE(earth != 0);
    ArrayList<char> data;
    int value;
    while ( (value = fgetc(earth)) != EOF ) {
        data.add((char)value);
    }
    fclose(earth);
    char* buffer = new char[data.size()];
    long int i;
    for ( i = 0; i < data.size(); i++ ) {
        buffer[i] = data.get(i);
    }
    folder.writeBytes("earth.png", buffer, (int)data.size());
    delete[] buffer;
    const char* lines[] = {"v 0 0 0", "v 1 0 0", "v 0 1 0", "usemap earth.png", "f 1 2 3",
        "usemap (null)", "f 1 2 3", "usemap absent.png", "usemap earth.png", "f 1 2 3",
        "usemap absent.png"};
    String file = WRITE(folder, "textures.obj", lines);
    SimpleScene scene;

    // Action
    ArrayList<TriangleMesh>* list = meshes(&scene, file);

    // Assert
    ASSERT_TRUE(list != 0);
    TriangleMesh& mesh = list->get(0);
#ifdef VITRAL_WITH_PNG
    ASSERT_EQ(mesh.getTextures().size(), 1);
    EXPECT_TRUE(mesh.getTextures().get(0) != 0);
    const int ranges[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1};
    EXPECT_TRUE(hasRanges(mesh.getTextureRanges(), ranges, 6));
#else
    // Without PNG support no texture can be read
    EXPECT_EQ(mesh.getTextures().size(), 0);
    EXPECT_EQ(mesh.getTextureRanges().size(), 6);
#endif
}

TEST(ReaderObjTest, given_brokenFiles_when_reading_then_returnsTheProblem)
{
    // 1. Arrange
    ObjFolder folder;
    const char* lines[] = {"v 1 2", "vn 1 x 2", "vt 1", "usemtl", "mtllib", "usemap"};
    const char* brokenMaterial[] = {"newmtl red", "Kd 1 0"};
    WRITE(folder, "broken.mtl", brokenMaterial);
    const char* libraryLines[] = {"mtllib broken.mtl"};
    String brokenLibrary = WRITE(folder, "library.obj", libraryLines);
    const char* numberMaterial[] = {"Ns x"};
    WRITE(folder, "number.mtl", numberMaterial);
    const char* numberLines[] = {"mtllib number.mtl"};
    String brokenNumber = WRITE(folder, "number.obj", numberLines);
    String files[9];
    String problems[9];
    int i;
    for ( i = 0; i < 6; i++ ) {
        char name[16];
        sprintf(name, "broken%d.obj", i);
        files[i] = folder.write(name, &lines[i], 1);
        problems[i] = String("\"") + lines[i] + "\" is malformed";
    }
    files[6] = brokenLibrary;
    problems[6] = "\"Kd 1 0\" is malformed";
    files[7] = brokenNumber;
    problems[7] = "\"Ns x\" is malformed";
    files[8] = VITRAL_REPOSITORY_ROOT "/etc/geometry/absent.obj";
    problems[8] = "cannot be read";

    for ( i = 0; i < 9; i++ ) {
        SimpleScene scene;
        String problem;

        // Action
        SimpleBody* body = read(&scene, files[i], &problem);

        // Assert
        EXPECT_TRUE(body == 0);
        EXPECT_TRUE(problem.indexOf(problems[i]) >= 0);
    }
}

VITRAL_TEST_MAIN()
