package vsdk.toolkit.io.geometry.vtk;

import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;

class ReaderVtkTest
{
    private static String path()
    {
        return tempDir() + "reader_vtk_" + Thread.currentThread().getId() +
            ".vtk";
    }

    private static SimpleScene importBytes(byte[] bytes) throws Exception
    {
        String path = path();
        SimpleScene scene = new SimpleScene();

        try ( FileOutputStream out = new FileOutputStream(path) ) {
            out.write(bytes);
        }
        try {
            EnvironmentPersistence.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }
        return scene;
    }

    /** Binary VTK file: text lines, and int or float arrays. */
    private static final class VtkFile
    {
        private final ByteArrayOutputStream bytes =
            new ByteArrayOutputStream();
        private final DataOutputStream out = new DataOutputStream(bytes);

        VtkFile line(String text) throws IOException
        {
            out.write((text + "\n").getBytes(StandardCharsets.US_ASCII));
            return this;
        }

        VtkFile ints(int... values) throws IOException
        {
            for ( int value : values ) {
                out.writeInt(value);
            }
            return line("");
        }

        VtkFile floats(double... values) throws IOException
        {
            for ( double value : values ) {
                out.writeFloat((float)value);
            }
            return line("");
        }

        static VtkFile polyData() throws IOException
        {
            return new VtkFile().line("# vtk DataFile Version 3.0")
                .line("test").line("BINARY").line("DATASET POLYDATA");
        }

        byte[] toBytes()
        {
            return bytes.toByteArray();
        }
    }

    private static final double[] SQUARE = {
        0, 0, 0, 1000, 0, 0, 1000, 1000, 0, 0, 1000, 0};

    @Test
    void given_meshWrittenByWriterVtk_when_importing_then_keepsItsGeometry()
        throws Exception
    {
        // 1. Arrange
        SimpleScene original = new SimpleScene();
        EnvironmentPersistence.importEnvironment(new File(
            vitralRepositoryRoot() + "/etc/geometry/box.3ds"), original);
        TriangleMesh box = (TriangleMesh)original.getSimpleBodies().get(0)
            .getGeometry();
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1.0));
        original.getSimpleBodies().add(0, sphere);
        original.getSimpleBodies().add(original.getSimpleBodies().get(1));
        ByteArrayOutputStream written = new ByteArrayOutputStream();

        // Action
        EnvironmentPersistence.exportEnvironmentVtk(written, original);
        SimpleScene scene = importBytes(written.toByteArray());

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        TriangleMesh mesh = (TriangleMesh)scene.getSimpleBodies().get(0)
            .getGeometry();
        assertThat(mesh.getTriangleIndexes())
            .containsExactly(box.getTriangleIndexes());
        for ( int i = 0; i < box.getVertexPositions().length; i++ ) {
            assertThat(mesh.getVertexPositions()[i])
                .isCloseTo(box.getVertexPositions()[i], within(1.0e-5));
            assertThat(mesh.getVertexNormals()[i])
                .isCloseTo(box.getVertexNormals()[i], within(1.0e-6));
        }
        assertThat(mesh.getTriangleNormals()[2]).isCloseTo(-1.0,
            within(1.0e-9));
    }

    @Test
    void given_stripsAndPolygons_when_importing_then_addsABodyForEach()
        throws Exception
    {
        // 1. Arrange
        byte[] file = VtkFile.polyData()
            .line("POINTS 4 float").floats(SQUARE)
            .line("TRIANGLE_STRIPS 1 5").ints(4, 0, 1, 3, 2)
            .line("POLYGONS 2 9").ints(4, 0, 1, 2, 3, 3, 0, 2, 3)
            .line("CELL_DATA 2")
            .toBytes();

        // Action
        SimpleScene scene = importBytes(file);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(2);
        TriangleStripMesh strips = (TriangleStripMesh)scene.getSimpleBodies()
            .get(0).getGeometry();
        assertThat(strips.getStrips()[0]).containsExactly(0, 1, 3, 2);
        TriangleMesh mesh = (TriangleMesh)scene.getSimpleBodies().get(1)
            .getGeometry();
        assertThat(mesh.getVertexPositions()[3]).isEqualTo(1.0);
        assertThat(mesh.getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 2, 3, 0, 2, 3);
        assertThat(mesh.getVertexNormals()[2]).isCloseTo(1.0, within(1e-9));
    }

    @Test
    void given_wrongFiles_when_importing_then_throws() throws Exception
    {
        // 1. Arrange
        byte[][] files = {
            new VtkFile().line("solid stl").toBytes(),
            new VtkFile().line("# vtk DataFile Version 3.0").line("t")
                .line("ASCII").toBytes(),
            new VtkFile().line("# vtk DataFile Version 3.0").line("t")
                .line("BINARY").line("POINTS 1 float").toBytes(),
            VtkFile.polyData().line("POINTS 1 double").toBytes(),
            VtkFile.polyData().line("POINTS").toBytes(),
            VtkFile.polyData().line("POLYGONS 1 many").toBytes(),
            VtkFile.polyData().line("POINT_DATA 1").line("SCALARS s float")
                .toBytes(),
            VtkFile.polyData().line("LINES 1 3").toBytes()
        };
        String[] problems = {"bad header", "ASCII mode", "without DATASET",
            "not of type float", "misses its size", "has the size many",
            "only NORMALS", "\"LINES 1 3\" is not supported"};

        for ( int i = 0; i < files.length; i++ ) {
            final byte[] file = files[i];

            // Action / Assert
            assertThatThrownBy(() -> importBytes(file)).as("case %d", i)
                .isInstanceOf(IOException.class)
                .hasMessageContaining(problems[i]);
        }
    }
}
