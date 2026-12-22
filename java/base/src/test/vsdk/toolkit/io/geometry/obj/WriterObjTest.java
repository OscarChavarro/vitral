package vsdk.toolkit.io.geometry.obj;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;

class WriterObjTest
{
    /**
    A triangle at the height z: (0, 0, z), (1, 0, z) and (0, 1, z), with the
    texture coordinates (0, 0), (1, 0) and (0, 1) and the normal (0, 0, 1)
    when asked for.
    */
    private static TriangleMesh triangle(double z, boolean withUvs,
        boolean withNormals)
    {
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(3);
        double[] positions = mesh.getVertexPositions();
        positions[3] = 1;
        positions[7] = 1;
        positions[2] = positions[5] = positions[8] = z;
        if ( withUvs ) {
            mesh.initVertexUvsArray();
            mesh.getVertexUvs()[2] = 1;
            mesh.getVertexUvs()[5] = 1;
        }
        if ( withNormals ) {
            mesh.initVertexNormalsArray();
            double[] normals = mesh.getVertexNormals();
            normals[2] = normals[5] = normals[8] = 1;
        }
        mesh.initTriangleArrays(1);
        mesh.getTriangleIndexes()[1] = 1;
        mesh.getTriangleIndexes()[2] = 2;
        return mesh;
    }

    private static SimpleScene scene(Geometry... geometries)
    {
        SimpleScene scene = new SimpleScene();
        for ( Geometry geometry : geometries ) {
            SimpleBody body = new SimpleBody();
            body.setGeometry(geometry);
            scene.getSimpleBodies().add(body);
        }
        return scene;
    }

    private static String write(SimpleScene scene) throws Exception
    {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        WriterObj.exportEnvironment(out, scene);
        return out.toString(StandardCharsets.UTF_8);
    }

    /** The position of a corner of the triangles of the mesh. */
    private static double[] cornerPosition(TriangleMesh mesh, int corner)
    {
        int vertex = mesh.getTriangleIndexes()[corner];
        double[] positions = mesh.getVertexPositions();
        return new double[] {positions[3 * vertex],
            positions[3 * vertex + 1], positions[3 * vertex + 2]};
    }

    private static String[] faces(String text)
    {
        return Arrays.stream(text.split("\n"))
            .filter(line -> line.startsWith("f ")).toArray(String[]::new);
    }

    @Test
    void given_meshWithUvsAndNormals_when_writing_then_writesItYUp()
        throws Exception
    {
        // 1. Arrange
        SimpleScene scene = scene(triangle(2, true, true));

        // Action
        String text = write(scene);

        // Assert
        assertThat(text).isEqualTo(String.join("\n",
            "# OBJ File generated with VitralSDK.",
            "# http://sophia.javeriana.edu.co/~ochavarr",
            "# 3 vertex positions",
            "v 0.0 2.0 0.0",
            "v 1.0 2.0 0.0",
            "v 0.0 2.0 -1.0",
            "# 3 vertex texture coordinates",
            "vt 0.0 0.0",
            "vt 1.0 0.0",
            "vt 0.0 1.0",
            "# 3 vertex normals",
            "vn 0.0 1.0 0.0",
            "vn 0.0 1.0 0.0",
            "vn 0.0 1.0 0.0",
            "# 1 triangles",
            "o NewObject",
            "f 1/1/1 2/2/2 3/3/3",
            ""));
    }

    @Test
    void given_threeMeshes_when_writing_then_numbersTheVerticesOfEachAfterTheOthers()
        throws Exception
    {
        // 1. Arrange
        SimpleScene scene = scene(triangle(0, false, false),
            triangle(1, false, false), triangle(2, false, false));

        // Action
        String text = write(scene);

        // Assert
        assertThat(faces(text)).containsExactly("f 1 2 3", "f 4 5 6",
            "f 7 8 9");
    }

    @Test
    void given_meshesWithOnlyUvsOrOnlyNormals_when_writing_then_cornersReferToWhatTheyHave()
        throws Exception
    {
        // 1. Arrange
        SimpleScene scene = scene(triangle(0, true, false),
            triangle(1, false, true));

        // Action
        String text = write(scene);

        // Assert
        assertThat(faces(text)).containsExactly("f 1/1 2/2 3/3",
            "f 4//4 5//5 6//6");
    }

    @Test
    void given_sceneOfSeveralGeometries_when_readingTheFileBack_then_hasItsMeshes()
        throws Exception
    {
        // 1. Arrange
        TriangleMesh mesh = triangle(2, true, true);
        FunctionalExplicitSurface surface =
            new FunctionalExplicitSurface("x*y");
        SimpleScene scene = scene(mesh, new Sphere(1), surface);
        String path = tempDir() + "writerObj_" +
            Thread.currentThread().getId() + ".obj";
        try ( OutputStream out = new FileOutputStream(path) ) {
            EnvironmentPersistence.exportEnvironmentObj(out, scene);
        }
        SimpleScene back = new SimpleScene();

        // Action
        try {
            EnvironmentPersistence.importEnvironment(new File(path), back);
        }
        finally {
            removeFile(path);
        }

        // Assert
        assertThat(back.getSimpleBodies()).hasSize(1);
        List<TriangleMesh> meshes = ((TriangleMeshGroup)back.getSimpleBodies()
            .get(0).getGeometry()).getMeshes();
        TriangleMesh[] originals = {mesh, surface.getInternalTriangleMesh()};
        assertThat(meshes).hasSize(2);
        for ( int i = 0; i < 2; i++ ) {
            assertThat(meshes.get(i).getNumTriangles())
                .isEqualTo(originals[i].getNumTriangles());
            for ( int corner = 0; corner < 3 * originals[i].getNumTriangles();
                  corner++ ) {
                double[] expected = cornerPosition(originals[i], corner);
                double[] read = cornerPosition(meshes.get(i), corner);
                for ( int k = 0; k < 3; k++ ) {
                    assertThat(read[k]).as("mesh %d, corner %d", i, corner)
                        .isCloseTo(expected[k], within(1e-12));
                }
            }
        }
    }
}
