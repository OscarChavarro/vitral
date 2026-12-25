package vsdk.toolkit.gui.viewer.md2;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.Md2Mesh;

import static org.assertj.core.api.Assertions.assertThat;

/**
The element paths of the MD2 viewer (`doc/assetViewerContract.md`), on a
model of two triangles and two OpenGL commands (a strip and a fan), whose
third command is the count of zero that ends them.
*/
class Md2ViewerElementPathTest
{
    private static Md2Mesh createMesh()
    {
        Md2Mesh mesh = new Md2Mesh();

        mesh.setNumTriangles(2);
        mesh.setTriangles(new int[][] {
            {0, 1, 2}, {0, 1, 2}, {2, 1, 3}, {2, 1, 3}});
        mesh.getGlCmdIsStrip().add(true);
        mesh.getGlCmdIsStrip().add(false);
        return mesh;
    }

    /** The kind, index and corner of the selection of a path, or "null". */
    private static String parse(String elementName)
    {
        Md2ViewerSelection selection = Md2ViewerElementPath.parse(
            elementName, "type", createMesh());
        if ( selection == null ) {
            return "null";
        }
        return selection.getKind() + " " + selection.getIndex() + " " +
            selection.getCorner();
    }

    @Test
    void given_theRootPath_when_parsed_then_itIsTheWholeModel()
    {
        // 1. Arrange
        String elementName = Md2ViewerElementPath.ROOT;

        // Action
        boolean root = Md2ViewerElementPath.isRoot(elementName);
        String selection = parse(elementName);

        // Assert
        assertThat(root).isTrue();
        assertThat(Md2ViewerElementPath.isRoot("md2.triangles[0]")).isFalse();
        assertThat(selection).isEqualTo("null");
    }

    @Test
    void given_trianglePaths_when_parsed_then_theyNameTheTriangle()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();

        // Action
        Md2ViewerSelection selection = Md2ViewerElementPath.parse(
            "md2.triangles.triangle[1]", "int[][]", mesh);

        // Assert
        assertThat(selection.getKind())
            .isEqualTo(Md2ViewerSelectionKind.TRIANGLE);
        assertThat(selection.getIndex()).isEqualTo(1);
        assertThat(selection.getCorner()).isEqualTo(-1);
        assertThat(selection.getElementName())
            .isEqualTo("md2.triangles.triangle[1]");
        assertThat(selection.getType()).isEqualTo("int[][]");
        assertThat(parse("md2.triangles[1]")).isEqualTo("TRIANGLE 1 -1");
        assertThat(parse("md2.triangles.triangle[0].vertexIndices"))
            .isEqualTo("TRIANGLE 0 -1");
    }

    @Test
    void given_cornerPaths_when_parsed_then_theCornerIsEmphasized()
    {
        // 1. Arrange
        String[] elementNames = {
            "md2.triangles.triangle[1].vertexIndices.indices[2]",
            "md2.triangles.triangle[1].texCoordIndices.indices[0]",
            "md2.triangles[1].vertexIndices[1]",
            "md2.triangles[1].vertexIndices.indices[3]",
            "md2.triangles[1].otherIndices.indices[2]"
        };

        // Action
        String[] selections = new String[elementNames.length];
        for ( int i = 0; i < elementNames.length; i++ ) {
            selections[i] = parse(elementNames[i]);
        }

        // Assert
        assertThat(selections).containsExactly("TRIANGLE 1 2",
            "TRIANGLE 1 0", "TRIANGLE 1 1", "TRIANGLE 1 -1",
            "TRIANGLE 1 -1");
    }

    @Test
    void given_glCommandPaths_when_parsed_then_theyNameTheCommand()
    {
        // 1. Arrange
        String[] elementNames = {
            "md2.glCommands.glCommand[1]",
            "md2.glCommands[0]",
            "md2.glCommands.glCommand[1].vertices.vertex[0]"
        };

        // Action
        String[] selections = new String[elementNames.length];
        for ( int i = 0; i < elementNames.length; i++ ) {
            selections[i] = parse(elementNames[i]);
        }

        // Assert
        assertThat(selections).containsExactly("GL_COMMAND 1 -1",
            "GL_COMMAND 0 -1", "GL_COMMAND 1 -1");
    }

    @Test
    void given_indicesOutOfRange_when_parsed_then_nothingIsSelected()
    {
        // 1. Arrange
        String[] elementNames = {
            "md2.triangles.triangle[2]",
            "md2.triangles[99999999999]",
            "md2.glCommands.glCommand[2]",
            "md2.glCommands[3]"
        };

        // Action
        String[] selections = new String[elementNames.length];
        for ( int i = 0; i < elementNames.length; i++ ) {
            selections[i] = parse(elementNames[i]);
        }

        // Assert
        assertThat(selections).containsOnly("null");
    }

    @Test
    void given_otherPaths_when_parsed_then_nothingIsSelected()
    {
        // 1. Arrange
        String[] elementNames = {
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

        // Action
        String[] selections = new String[elementNames.length];
        for ( int i = 0; i < elementNames.length; i++ ) {
            selections[i] = parse(elementNames[i]);
        }

        // Assert
        assertThat(selections).containsOnly("null");
    }

    @Test
    void given_aModelWithoutTriangles_when_aTriangleIsParsed_then_nothingIsSelected()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();
        mesh.setTriangles(null);

        // Action
        Md2ViewerSelection selection = Md2ViewerElementPath.parse(
            "md2.triangles[0]", "int[][]", mesh);

        // Assert
        assertThat(selection).isNull();
    }
}
