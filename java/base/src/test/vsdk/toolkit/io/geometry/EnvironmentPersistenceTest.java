package vsdk.toolkit.io.geometry;

import java.io.File;
import java.io.FileOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.zip.GZIPOutputStream;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;
import static vsdk.toolkit.GTestAssertions.writeFile;

/**
The scenes are read by the reader of the extension of their file, in upper or
lower case. The readers themselves are tested on their own.
*/
class EnvironmentPersistenceTest
{
    private static final String ASE_TRIANGLE =
        "*3DSMAX_ASCIIEXPORT\t200\n" +
        "*GEOMOBJECT {\n" +
        "\t*NODE_NAME \"Tri01\"\n" +
        "\t*MESH {\n" +
        "\t\t*MESH_VERTEX_LIST {\n" +
        "\t\t\t*MESH_VERTEX 0\t0 0 0\n" +
        "\t\t\t*MESH_VERTEX 1\t1 0 0\n" +
        "\t\t\t*MESH_VERTEX 2\t0 1 0\n" +
        "\t\t}\n" +
        "\t\t*MESH_FACE_LIST {\n" +
        "\t\t\t*MESH_FACE 0: A: 0 B: 1 C: 2 AB: 1 BC: 1 CA: 1\n" +
        "\t\t}\n" +
        "\t}\n" +
        "}\n";

    private static final String VRML_TRIANGLE =
        "#VRML V2.0 utf8\n" +
        "Shape { geometry IndexedFaceSet {\n" +
        "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n" +
        "  coordIndex [ 0 1 2 -1 ]\n" +
        "} }\n";

    private static String path(String name)
    {
        return tempDir() + "environment_" + Thread.currentThread().getId() +
            "_" + name;
    }

    private static SimpleScene importFile(String path) throws Exception
    {
        SimpleScene scene = new SimpleScene();
        try {
            EnvironmentPersistence.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }
        return scene;
    }

    private static int trianglesOf(SimpleScene scene)
    {
        Object geometry = scene.getSimpleBodies().get(0).getGeometry();
        if ( geometry instanceof TriangleMeshGroup ) {
            return ((TriangleMeshGroup)geometry).getMeshAt(0).getNumTriangles();
        }
        return ((TriangleMesh)geometry).getNumTriangles();
    }

    @Test
    void given_plyFile_when_importing_then_readsItsMesh()
        throws Exception
    {
        // 1. Arrange
        File file = new File(vitralRepositoryRoot() + "/etc/geometry/mug.ply");
        SimpleScene scene = new SimpleScene();

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        assertThat(trianglesOf(scene)).isEqualTo(3450);
    }

    @Test
    void given_aseAndVrmlFiles_when_importing_then_readsThemWhateverTheCaseOfTheExtension()
        throws Exception
    {
        // 1. Arrange
        String[] names = {"triangle.ase", "triangle.ASE", "triangle.wrl",
                          "triangle.WRL"};
        String[] texts = {ASE_TRIANGLE, ASE_TRIANGLE, VRML_TRIANGLE,
                          VRML_TRIANGLE};

        for ( int i = 0; i < names.length; i++ ) {
            String path = path(names[i]);
            writeFile(path, texts[i]);

            // Action
            SimpleScene scene = importFile(path);

            // Assert
            assertThat(scene.getSimpleBodies()).as(names[i]).hasSize(1);
            assertThat(trianglesOf(scene)).as(names[i]).isEqualTo(1);
        }
    }

    @Test
    void given_gzipFile_when_importing_then_readsItAsVrml()
        throws Exception
    {
        // 1. Arrange
        String path = path("triangle.wrl.gz");
        try ( GZIPOutputStream out =
                  new GZIPOutputStream(new FileOutputStream(path)) ) {
            out.write(VRML_TRIANGLE.getBytes(StandardCharsets.UTF_8));
        }

        // Action
        SimpleScene scene = importFile(path);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        assertThat(trianglesOf(scene)).isEqualTo(1);
    }

    @Test
    void given_fileOfAnUnknownExtension_when_importing_then_leavesTheSceneEmpty()
        throws Exception
    {
        // 1. Arrange
        String path = path("triangle.txt");
        writeFile(path, VRML_TRIANGLE);

        // Action
        SimpleScene scene = importFile(path);

        // Assert
        assertThat(scene.getSimpleBodies()).isEmpty();
    }
}
