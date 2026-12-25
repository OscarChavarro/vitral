#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"

// Port of java/base/src/test/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPathTest.java:
// the element paths of the MD2 viewer (doc/assetViewerContract.md), on a
// model of two triangles and two OpenGL commands (a strip and a fan), whose
// third command is the count of zero that ends them.

static ArrayList<int>
row(int a, int b, int c)
{
    ArrayList<int> values;

    values.add(a);
    values.add(b);
    values.add(c);
    return values;
}

static void
initMesh(Md2Mesh &mesh)
{
    mesh.setNumTriangles(2);
    mesh.getTriangles().add(row(0, 1, 2));
    mesh.getTriangles().add(row(0, 1, 2));
    mesh.getTriangles().add(row(2, 1, 3));
    mesh.getTriangles().add(row(2, 1, 3));
    mesh.getGlCmdIsStrip().add(TRUE);
    mesh.getGlCmdIsStrip().add(FALSE);
}

/** The kind, index and corner of the selection of a path, or "null" */
static String
parse(const char *elementName)
{
    Md2Mesh mesh;
    Md2ViewerSelection *selection;
    String text;

    initMesh(mesh);
    selection = Md2ViewerElementPath::parse(String(elementName), String("type"), &mesh);
    if ( selection == NULL ) {
        return String("null");
    }
    if ( selection->getKind() == Md2ViewerSelectionKind::TRIANGLE ) {
        text = "TRIANGLE ";
    }
    else {
        text = "GL_COMMAND ";
    }
    text += String::valueOf(selection->getIndex()) + " " + String::valueOf(selection->getCorner());
    delete selection;
    return text;
}

/** Checks the selection of each path */
static void
expectSelections(const char *const *elementNames, const char *const *expected, int count)
{
    int i;

    for ( i = 0; i < count; i++ ) {
        String selection = parse(elementNames[i]);
        if ( !selection.equals(expected[i]) ) {
            printf("Path \"%s\"\n", elementNames[i]);
        }
        EXPECT_STREQ(expected[i], selection.c_str());
    }
}

TEST(Md2ViewerElementPathTest, given_theRootPath_when_parsed_then_itIsTheWholeModel)
{
    // 1. Arrange
    String elementName(Md2ViewerElementPath::ROOT);

    // Action
    BOOLEAN root = Md2ViewerElementPath::isRoot(elementName);
    String selection = parse(Md2ViewerElementPath::ROOT);

    // Assert
    EXPECT_TRUE(root);
    EXPECT_FALSE(Md2ViewerElementPath::isRoot(String("md2.triangles[0]")));
    EXPECT_STREQ("null", selection.c_str());
}

TEST(Md2ViewerElementPathTest, given_trianglePaths_when_parsed_then_theyNameTheTriangle)
{
    // 1. Arrange
    Md2Mesh mesh;
    initMesh(mesh);

    // Action
    Md2ViewerSelection *selection = Md2ViewerElementPath::parse(
        String("md2.triangles.triangle[1]"), String("int[][]"), &mesh);

    // Assert
    ASSERT_TRUE(selection != NULL);
    EXPECT_TRUE(selection->getKind() == Md2ViewerSelectionKind::TRIANGLE);
    EXPECT_EQ(1, selection->getIndex());
    EXPECT_EQ(-1, selection->getCorner());
    EXPECT_STREQ("md2.triangles.triangle[1]", selection->getElementName().c_str());
    EXPECT_STREQ("int[][]", selection->getType().c_str());
    EXPECT_STREQ("TRIANGLE 1 -1", parse("md2.triangles[1]").c_str());
    EXPECT_STREQ("TRIANGLE 0 -1", parse("md2.triangles.triangle[0].vertexIndices").c_str());
    delete selection;
}

TEST(Md2ViewerElementPathTest, given_cornerPaths_when_parsed_then_theCornerIsEmphasized)
{
    // 1. Arrange
    static const char *const elementNames[] = {
        "md2.triangles.triangle[1].vertexIndices.indices[2]",
        "md2.triangles.triangle[1].texCoordIndices.indices[0]",
        "md2.triangles[1].vertexIndices[1]",
        "md2.triangles[1].vertexIndices.indices[3]",
        "md2.triangles[1].otherIndices.indices[2]"
    };
    static const char *const expected[] = {
        "TRIANGLE 1 2", "TRIANGLE 1 0", "TRIANGLE 1 1", "TRIANGLE 1 -1", "TRIANGLE 1 -1"
    };

    // Action / Assert
    expectSelections(elementNames, expected, 5);
}

TEST(Md2ViewerElementPathTest, given_glCommandPaths_when_parsed_then_theyNameTheCommand)
{
    // 1. Arrange
    static const char *const elementNames[] = {
        "md2.glCommands.glCommand[1]",
        "md2.glCommands[0]",
        "md2.glCommands.glCommand[1].vertices.vertex[0]"
    };
    static const char *const expected[] = {
        "GL_COMMAND 1 -1", "GL_COMMAND 0 -1", "GL_COMMAND 1 -1"
    };

    // Action / Assert
    expectSelections(elementNames, expected, 3);
}

TEST(Md2ViewerElementPathTest, given_indicesOutOfRange_when_parsed_then_nothingIsSelected)
{
    // 1. Arrange
    static const char *const elementNames[] = {
        "md2.triangles.triangle[2]",
        "md2.triangles[99999999999]",
        "md2.glCommands.glCommand[2]",
        "md2.glCommands[3]"
    };
    static const char *const expected[] = {"null", "null", "null", "null"};

    // Action / Assert
    expectSelections(elementNames, expected, 4);
}

TEST(Md2ViewerElementPathTest, given_otherPaths_when_parsed_then_nothingIsSelected)
{
    // 1. Arrange
    static const char *const elementNames[] = {
        "",
        "md2.",
        "md2.triangles",
        "md2.triangles.triangle",
        "md2.triangles.vertex[0]",
        "md2..triangles[0]",
        "md2.triangles[0].",
        "md2.frames.frame[0]",
        "quake.triangles[0]",
        "md2.triangles[-1]",
        "md2.triangles[a]"
    };
    static const char *const expected[] = {
        "null", "null", "null", "null", "null", "null", "null", "null", "null", "null", "null"
    };

    // Action / Assert
    expectSelections(elementNames, expected, 11);
}

TEST(Md2ViewerElementPathTest, given_aModelWithoutTriangles_when_aTriangleIsParsed_then_nothingIsSelected)
{
    // 1. Arrange
    Md2Mesh mesh;
    initMesh(mesh);
    // Java sets the list to null: it is never null here
    mesh.getTriangles().clear();

    // Action
    Md2ViewerSelection *selection = Md2ViewerElementPath::parse(
        String("md2.triangles[0]"), String("int[][]"), &mesh);

    // Assert
    EXPECT_TRUE(selection == NULL);
    delete selection;
}

VITRAL_TEST_MAIN()
