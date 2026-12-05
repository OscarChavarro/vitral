package vsdk.toolkit.io.geometry;

import java.io.File;
import java.io.IOException;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.writeFile;

class ReaderAseTest
{
    private static final String HEADER =
        "*3DSMAX_ASCIIEXPORT\t200\n" +
        "*COMMENT \"AsciiExport Version  2,00 - Mon Jan 01 00:00:00 2007\"\n" +
        "*SCENE {\n" +
        "\t*SCENE_FILENAME \"box.max\"\n" +
        "\t*SCENE_BACKGROUND_STATIC 0.0000\t0.0000\t0.0000\n" +
        "}\n" +
        "*MATERIAL_LIST {\n" +
        "\t*MATERIAL 0 {\n" +
        "\t\t*MATERIAL_NAME \"red\"\n" +
        "\t}\n" +
        "}\n";

    private static String face(int number, int a, int b, int c, String tail)
    {
        return "\t\t\t*MESH_FACE " + number + ": A: " + a + " B: " + b +
            " C: " + c + " AB: 1 BC: 1 CA: 1\t" + tail + "\n";
    }

    private static String vertex(int number, String coordinates)
    {
        return "\t\t\t*MESH_VERTEX " + number + "\t" + coordinates + "\n";
    }

    /** A geometric object with the vertices and faces given. */
    private static String object(String name, String vertices, String faces)
    {
        return "*GEOMOBJECT {\n" +
            "\t*NODE_NAME \"" + name + "\"\n" +
            "\t*NODE_TM {\n" +
            "\t\t*NODE_NAME \"" + name + "\"\n" +
            "\t\t*TM_ROW0 1.0000\t0.0000\t0.0000\n" +
            "\t}\n" +
            "\t*MESH {\n" +
            "\t\t*TIMEVALUE 0\n" +
            "\t\t*MESH_NUMVERTEX 0\n" +
            "\t\t*MESH_VERTEX_LIST {\n" + vertices + "\t\t}\n" +
            "\t\t*MESH_FACE_LIST {\n" + faces + "\t\t}\n" +
            "\t\t*MESH_NORMALS {\n" +
            "\t\t\t*MESH_FACENORMAL 0\t0.0\t0.0\t1.0\n" +
            "\t\t}\n" +
            "\t}\n" +
            "\t*WIREFRAME_COLOR 0.1000\t0.2000\t0.3000\n" +
            "}\n";
    }

    private static final String SQUARE_VERTICES =
        vertex(0, "0.0\t0.0\t0.0") + vertex(1, "100.0\t0.0\t0.0") +
        vertex(2, "100.0\t100.0\t0.0") + vertex(3, "0.0\t100.0\t0.0") +
        vertex(4, "0.0\t0.0\t1.0e2") + "\t\t\t*COMMENT \"not a vertex\"\n";

    private static SimpleScene importText(String text) throws Exception
    {
        String path = tempDir() + "reader_ase_" + Thread.currentThread().getId() +
            ".ase";
        SimpleScene scene = new SimpleScene();

        writeFile(path, text);
        try {
            ReaderAse.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }
        return scene;
    }

    private static TriangleMeshGroup meshesOf(SimpleScene scene, int body)
    {
        return (TriangleMeshGroup)scene.getSimpleBodies().get(body)
            .getGeometry();
    }

    @Test
    void given_objectsAndGroups_when_importing_then_addsABodyPerMesh()
        throws Exception
    {
        // 1. Arrange
        String text = HEADER +
            object("Box01", SQUARE_VERTICES,
                face(0, 0, 1, 2, "*MESH_SMOOTHING 2 \t*MESH_MTLID 1") +
                face(1, 0, 2, 3, "*MESH_SMOOTHING 1,2 \t*MESH_MTLID 0") +
                face(2, 0, 1, 4, "*MESH_SMOOTHING 1 \t*MESH_MTLID 0") +
                "\t\t\t*COMMENT \"not a face\"\n") +
            "*GROUP \"pair\" {\n" +
            object("Tri01", vertex(0, "0 0 0") + vertex(1, "200 0 0") +
                vertex(2, "0 200 0"), face(0, 0, 1, 2, "*MESH_SMOOTHING 3")) +
            "\t*HELPEROBJECT {\n\t\t*NODE_NAME \"Dummy01\"\n\t}\n" +
            "}\n" +
            "*LIGHTOBJECT {\n\t*NODE_NAME \"Omni01\"\n}\n" +
            "*GEOMOBJECT {\n\t*NODE_NAME \"NoMesh\"\n}\n";

        // Action
        SimpleScene scene = importText(text);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(2);
        assertThat(scene.getSimpleBodies().get(0).getName())
            .isEqualTo("Box01");
        assertThat(scene.getSimpleBodies().get(1).getName())
            .isEqualTo("Tri01");

        TriangleMeshGroup box = meshesOf(scene, 0);
        assertThat(box.getMeshes()).hasSize(2);
        TriangleMesh groupOne = box.getMeshes().get(0);
        assertThat(groupOne.getVertexPositions()).containsExactly(
            0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1);
        assertThat(groupOne.getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 3, 4);
        TriangleMesh groupTwo = box.getMeshes().get(1);
        assertThat(groupTwo.getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 3, 1);

        TriangleMesh triangle = meshesOf(scene, 1).getMeshes().get(0);
        assertThat(triangle.getVertexPositions())
            .containsExactly(0, 0, 0, 2, 0, 0, 0, 2, 0);
    }

    @Test
    void given_facesWithoutSmoothingGroup_when_importing_then_keepsThemInOneMesh()
        throws Exception
    {
        // 1. Arrange
        String text = object("Square", SQUARE_VERTICES,
            face(0, 0, 1, 2, "*MESH_SMOOTHING \t*MESH_MTLID 0") +
            face(1, 0, 2, 3, "") +
            face(2, 0, 3, 4, "*MESH_SMOOTHING 1"));

        // Action
        SimpleScene scene = importText(text);

        // Assert
        TriangleMeshGroup meshes = meshesOf(scene, 0);
        assertThat(meshes.getMeshes()).hasSize(2);
        assertThat(meshes.getMeshes().get(0).getNumTriangles()).isEqualTo(2);
        assertThat(meshes.getMeshes().get(1).getNumTriangles()).isEqualTo(1);
    }

    @Test
    void given_faceOfAMissingVertex_when_importing_then_leavesItOut()
        throws Exception
    {
        // 1. Arrange
        String text = object("Square", SQUARE_VERTICES,
            face(0, 0, 1, 9, "*MESH_SMOOTHING 1") +
            face(1, 0, 2, 3, "*MESH_SMOOTHING 1"));

        // Action
        SimpleScene scene = importText(text);

        // Assert
        TriangleMesh mesh = meshesOf(scene, 0).getMeshes().get(0);
        assertThat(mesh.getNumTriangles()).isEqualTo(1);
        assertThat(mesh.getNumVertices()).isEqualTo(3);
    }

    @Test
    void given_verticesOutOfOrder_when_importing_then_throwsWithTheLine()
    {
        // 1. Arrange
        String text = object("Bad", vertex(0, "0 0 0") + vertex(2, "1 0 0"),
            "");

        // Action / Assert
        assertThatThrownBy(() -> importText(text))
            .isInstanceOf(IOException.class)
            .hasMessageContaining("line 12")
            .hasMessageContaining("vertex 1 is expected");
    }

    @Test
    void given_malformedLines_when_importing_then_throws()
    {
        // 1. Arrange
        String[] texts = {
            object("Bad", vertex(0, "0 x 0"), ""),
            object("Bad", vertex(0, "0 0"), ""),
            object("Bad", SQUARE_VERTICES, "\t\t\t*MESH_FACE 0: A: 0 B: 1\n"),
            object("Bad", SQUARE_VERTICES, face(0, 0, 1, 2,
                "*MESH_SMOOTHING 1,x")),
            object("Bad", SQUARE_VERTICES, face(0, 0, 1, 2,
                "*MESH_SMOOTHING 1 *MESH_MTLID one")),
            "*GEOMOBJECT {\n\t*NODE_NAME\n}\n"
        };
        String[] problems = {"where a number is expected", "misses value 4",
            "misses the vertex C:", "smoothing groups \"1,x\"",
            "where an integer is expected", "misses value 1"};

        for ( int i = 0; i < texts.length; i++ ) {
            final String text = texts[i];

            // Action / Assert
            assertThatThrownBy(() -> importText(text)).as("case %d", i)
                .isInstanceOf(IOException.class)
                .hasMessageContaining(problems[i]);
        }
    }

    @Test
    void given_unclosedBlocksAndQuotes_when_importing_then_readsToTheEnd()
        throws Exception
    {
        // 1. Arrange
        String text = "*COMMENT \"open quote\n\n" +
            "*GEOMOBJECT {\n\t*NODE_NAME \"Open\n\t*MESH {\n" +
            "\t\t*MESH_VERTEX_LIST {\n" + vertex(0, "0 0 0") +
            vertex(1, "100 0 0") + vertex(2, "0 100 0") +
            "\t\t}\n\t\t*MESH_FACE_LIST {\n" + face(0, 0, 1, 2, "");

        // Action
        SimpleScene scene = importText(text);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        assertThat(scene.getSimpleBodies().get(0).getName())
            .isEqualTo("Open");
        assertThat(meshesOf(scene, 0).getMeshes().get(0).getNumTriangles())
            .isEqualTo(1);
    }
}
